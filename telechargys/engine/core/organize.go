package core

import (
	"encoding/json"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"sort"
	"strings"
	"sync"
	"time"
)

// ---------- dossiers par défaut et migration des anciennes installations ----------

// layoutVersion : 2 = fichiers rangés directement dans Téléchargements\<Catégorie>,
// catégories Documents, Vidéos, Musique, Compressés, Livres, Logiciels, Images, Autres.
const layoutVersion = 2

var bookExts = []string{"epub", "mobi", "azw", "azw3", "kfx", "fb2", "djvu", "cbz", "cbr", "ibooks"}

// migrateLayout met à niveau une installation existante sans perdre les réglages personnels (verrou tenu ou init).
func (m *Manager) migrateLayout(defaultDownloadDir string, old int) {
	if old >= layoutVersion {
		return
	}
	// ancien dossier par défaut Téléchargements\Telechargys -> Téléchargements (ordinateur uniquement)
	if m.Platform != "android" && filepath.Clean(m.S.DownloadDir) == filepath.Join(filepath.Clean(defaultDownloadDir), "Telechargys") {
		m.S.DownloadDir = defaultDownloadDir
	}
	hasBooks := false
	for i := range m.Cats {
		c := &m.Cats[i]
		switch {
		case c.ID == "archive" && c.Name == "Archives":
			c.Name = "Compressés"
			if c.Dir == "Archives" {
				c.Dir = "Compressés"
			}
		case c.ID == "program" && c.Name == "Programmes":
			c.Name = "Logiciels"
			if c.Dir == "Programmes" {
				c.Dir = "Logiciels"
			}
		case c.ID == "books":
			hasBooks = true
		}
	}
	if !hasBooks {
		// les livres numériques quittent « Documents » pour leur propre catégorie
		for i := range m.Cats {
			if m.Cats[i].ID == "document" {
				var keep []string
				for _, e := range m.Cats[i].Exts {
					if !containsStr(bookExts, e) {
						keep = append(keep, e)
					}
				}
				m.Cats[i].Exts = keep
			}
		}
		books := Category{ID: "books", Name: "Livres", Dir: "Livres", Exts: append([]string(nil), bookExts...)}
		pos := len(m.Cats)
		for i, c := range m.Cats {
			if c.ID == "other" {
				pos = i
			}
		}
		m.Cats = append(m.Cats[:pos], append([]Category{books}, m.Cats[pos:]...)...)
	}
	m.dirty = true
}

func containsStr(list []string, s string) bool {
	for _, x := range list {
		if x == s {
			return true
		}
	}
	return false
}

// ---------- rangement d'un dossier (Téléchargements) par catégorie ----------

// Move : un fichier à déplacer (ou déplacé).
type Move struct {
	From     string `json:"from"`
	To       string `json:"to"`
	Name     string `json:"name"`
	Category string `json:"category"`
	CatName  string `json:"catName"`
	Size     int64  `json:"size"`
}

// fichiers en cours d'écriture par un navigateur ou un logiciel : jamais touchés
var partialExts = []string{"tlpart", "crdownload", "part", "partial", "download", "opdownload", "tmp", "temp", "!ut", "bc!", "aria2", "filepart", "lock"}

func isPartial(name string) bool {
	l := strings.ToLower(name)
	if strings.HasPrefix(l, ".") || strings.HasPrefix(l, "~$") || l == "desktop.ini" || l == "thumbs.db" || l == ".ds_store" {
		return true
	}
	return containsStr(partialExts, extOf(l))
}

// organizeDir : dossier rangé (réglage, sinon le dossier de téléchargement).
func (m *Manager) organizeDir() string {
	if d := strings.TrimSpace(m.S.OrganizeDir); d != "" {
		return d
	}
	return m.S.DownloadDir
}

// PlanOrganize liste les fichiers posés à la racine de dir qui ont une catégorie, sans rien déplacer.
// minAge : on ignore les fichiers modifiés trop récemment (probablement encore en cours d'écriture).
func (m *Manager) PlanOrganize(dir string, minAge time.Duration) ([]Move, error) {
	m.mu.Lock()
	if dir == "" {
		dir = m.organizeDir()
	}
	busy := map[string]bool{}
	for _, d := range m.dls {
		if d.Status != StCompleted {
			busy[strings.ToLower(filepath.Join(d.Dir, d.FileName))] = true
		}
	}
	type target struct{ dir, id, name string }
	cats := map[string]target{}
	for _, c := range m.Cats {
		if c.ID == "other" {
			continue
		}
		cats[c.ID] = target{m.dirFor(c.ID), c.ID, c.Name}
	}
	resolve := func(name string) (target, bool) {
		t, ok := cats[m.categoryFor(name)]
		return t, ok
	}
	m.mu.Unlock()

	ents, err := os.ReadDir(dir)
	if err != nil {
		return nil, fmt.Errorf("dossier illisible : %v", err)
	}
	now := time.Now()
	var plan []Move
	taken := map[string]bool{}
	for _, e := range ents {
		if e.IsDir() || !e.Type().IsRegular() || isPartial(e.Name()) {
			continue
		}
		from := filepath.Join(dir, e.Name())
		if busy[strings.ToLower(from)] {
			continue
		}
		info, err := e.Info()
		if err != nil || now.Sub(info.ModTime()) < minAge {
			continue
		}
		t, ok := resolve(e.Name())
		if !ok || filepath.Clean(t.dir) == filepath.Clean(dir) {
			continue
		}
		to := uniquePath(filepath.Join(t.dir, e.Name()), func(p string) bool { return taken[strings.ToLower(p)] })
		taken[strings.ToLower(to)] = true
		plan = append(plan, Move{From: from, To: to, Name: e.Name(), Category: t.id, CatName: t.name, Size: info.Size()})
	}
	sort.Slice(plan, func(i, j int) bool {
		if plan[i].CatName != plan[j].CatName {
			return plan[i].CatName < plan[j].CatName
		}
		return strings.ToLower(plan[i].Name) < strings.ToLower(plan[j].Name)
	})
	return plan, nil
}

var organizeMu sync.Mutex

func (m *Manager) undoPath() string { return filepath.Join(m.dataDir, "rangement-annuler.json") }

// ApplyOrganize range les fichiers demandés (only = chemins choisis ; vide = tout le plan).
// Le plan est recalculé ici : l'interface ne peut faire déplacer que des fichiers réellement concernés.
func (m *Manager) ApplyOrganize(dir string, only []string, minAge time.Duration) ([]Move, []string, error) {
	organizeMu.Lock()
	defer organizeMu.Unlock()
	plan, err := m.PlanOrganize(dir, minAge)
	if err != nil {
		return nil, nil, err
	}
	want := map[string]bool{}
	for _, p := range only {
		want[filepath.Clean(p)] = true
	}
	var done []Move
	var errs []string
	for _, mv := range plan {
		if len(want) > 0 && !want[filepath.Clean(mv.From)] {
			continue
		}
		if err := os.MkdirAll(filepath.Dir(mv.To), 0o755); err != nil {
			errs = append(errs, mv.Name+" : "+err.Error())
			continue
		}
		if _, err := os.Stat(mv.To); err == nil { // apparu entre-temps : nouveau nom
			mv.To = uniquePath(mv.To, nil)
		}
		if err := moveFile(mv.From, mv.To); err != nil {
			errs = append(errs, mv.Name+" : "+friendlyErr(err).Error())
			continue
		}
		done = append(done, mv)
	}
	if len(done) > 0 {
		b, _ := json.Marshal(done) // dernier rangement : permet « Annuler »
		os.WriteFile(m.undoPath(), b, 0o600)
	}
	return done, errs, nil
}

// UndoOrganize remet à leur place les fichiers du dernier rangement.
func (m *Manager) UndoOrganize() (int, error) {
	organizeMu.Lock()
	defer organizeMu.Unlock()
	b, err := os.ReadFile(m.undoPath())
	if err != nil {
		return 0, errors.New("aucun rangement à annuler")
	}
	var moves []Move
	if json.Unmarshal(b, &moves) != nil {
		return 0, errors.New("historique de rangement illisible")
	}
	n := 0
	for i := len(moves) - 1; i >= 0; i-- {
		mv := moves[i]
		if _, err := os.Stat(mv.To); err != nil {
			continue // déplacé ou supprimé depuis
		}
		back := mv.From
		if _, err := os.Stat(back); err == nil {
			back = uniquePath(back, nil)
		}
		if moveFile(mv.To, back) == nil {
			n++
		}
	}
	os.Remove(m.undoPath())
	return n, nil
}

// autoOrganize : rangement automatique des fichiers qui arrivent dans le dossier (même ceux du navigateur).
func (m *Manager) autoOrganize() {
	m.mu.Lock()
	on := m.S.AutoOrganize && m.Platform != "android"
	m.mu.Unlock()
	if !on {
		return
	}
	done, _, err := m.ApplyOrganize("", nil, 45*time.Second)
	if err != nil || len(done) == 0 {
		return
	}
	body := done[0].Name + " → " + done[0].CatName
	if len(done) > 1 {
		body = fmt.Sprintf("%d fichiers rangés dans leurs dossiers", len(done))
	}
	m.mu.Lock()
	m.emit("notify", map[string]any{"kind": "info", "title": "Téléchargements rangés", "body": body})
	m.emit("organized", done)
	m.mu.Unlock()
}

// ---------- informations de connexion pour l'extension et les autres lancements ----------

// Instance : ce que l'application en marche publie dans son dossier de données.
type Instance struct {
	Port    int    `json:"port"`
	Token   string `json:"token"`
	Version string `json:"version"`
	PID     int    `json:"pid"`
}

// WriteInstance enregistre port et jeton (lisibles par l'utilisateur seul) pour le second lancement et l'extension.
func WriteInstance(dataDir string, port int, token string) error {
	b, _ := json.Marshal(Instance{Port: port, Token: token, Version: Version, PID: os.Getpid()})
	tmp := filepath.Join(dataDir, "instance.json.tmp")
	if err := os.WriteFile(tmp, b, 0o600); err != nil {
		return err
	}
	return os.Rename(tmp, filepath.Join(dataDir, "instance.json"))
}

// ReadInstance lit ce fichier.
func ReadInstance(dataDir string) (Instance, error) {
	var in Instance
	b, err := os.ReadFile(filepath.Join(dataDir, "instance.json"))
	if err != nil {
		return in, err
	}
	err = json.Unmarshal(b, &in)
	return in, err
}

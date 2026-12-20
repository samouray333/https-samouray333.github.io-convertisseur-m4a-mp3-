package core

import (
	"encoding/json"
	"os"
	"path/filepath"
	"sort"
	"strings"
	"testing"
	"time"
)

func touch(t *testing.T, p string, age time.Duration) {
	t.Helper()
	os.MkdirAll(filepath.Dir(p), 0o755)
	if err := os.WriteFile(p, []byte(filepath.Base(p)), 0o644); err != nil {
		t.Fatal(err)
	}
	old := time.Now().Add(-age)
	os.Chtimes(p, old, old)
}

func TestOrganizeDownloads(t *testing.T) {
	m := newTestManager(t)
	dir := m.S.DownloadDir
	files := map[string]string{ // fichier -> dossier attendu
		"Cours de maths.pdf":           "Documents",
		"exposé.docx":                  "Documents",
		"Film vacances.mkv":            "Vidéos",
		"clip.MP4":                     "Vidéos",
		"chanson.mp3":                  "Musique",
		"album.flac":                   "Musique",
		"photos.zip":                   "Compressés",
		"jeu.rar":                      "Compressés",
		"Le Petit Prince.epub":         "Livres",
		"manga tome 1.cbz":             "Livres",
		"setup_vlc.exe":                "Logiciels",
		"appli.apk":                    "Logiciels",
		"fond d'écran.jpg":             "Images",
		"inconnu.xyz":                  "",
		"film-en-cours.mp4.crdownload": "",
		"brouillon.tmp":                "",
		"desktop.ini":                  "",
	}
	for f := range files {
		touch(t, filepath.Join(dir, f), time.Hour)
	}
	touch(t, filepath.Join(dir, "tout-juste-fini.pdf"), 0)                     // trop récent : peut-être encore en cours d'écriture
	touch(t, filepath.Join(dir, "Documents", "Cours de maths.pdf"), time.Hour) // déjà un fichier du même nom
	os.MkdirAll(filepath.Join(dir, "Mes projets"), 0o755)                      // un dossier : jamais déplacé

	plan, err := m.PlanOrganize("", 10*time.Second)
	if err != nil {
		t.Fatal(err)
	}
	got := map[string]string{}
	for _, mv := range plan {
		got[mv.Name] = filepath.Base(filepath.Dir(mv.To))
	}
	for f, want := range files {
		if got[f] != want && !(want == "" && got[f] == "") {
			t.Errorf("%s : rangé dans %q, attendu %q", f, got[f], want)
		}
	}
	if _, ok := got["tout-juste-fini.pdf"]; ok {
		t.Error("fichier trop récent déplacé")
	}
	// rien n'a encore bougé
	if _, err := os.Stat(filepath.Join(dir, "chanson.mp3")); err != nil {
		t.Fatal("l'analyse a déplacé des fichiers")
	}
	// ranger seulement deux fichiers choisis
	done, errs, err := m.ApplyOrganize("", []string{filepath.Join(dir, "chanson.mp3"), filepath.Join(dir, "Cours de maths.pdf")}, 10*time.Second)
	if err != nil || len(errs) > 0 || len(done) != 2 {
		t.Fatalf("rangement partiel : %v %v %d", err, errs, len(done))
	}
	if _, err := os.Stat(filepath.Join(dir, "Musique", "chanson.mp3")); err != nil {
		t.Fatal("chanson non rangée")
	}
	if _, err := os.Stat(filepath.Join(dir, "Documents", "Cours de maths (1).pdf")); err != nil {
		t.Fatal("doublon écrasé au lieu d'être renommé")
	}
	if b, _ := os.ReadFile(filepath.Join(dir, "Documents", "Cours de maths.pdf")); string(b) != "Cours de maths.pdf" {
		t.Fatal("le fichier existant a été modifié")
	}
	// tout le reste
	done, _, _ = m.ApplyOrganize("", nil, 10*time.Second)
	if len(done) != 11 {
		t.Fatalf("%d fichiers rangés, 11 attendus", len(done))
	}
	left, _ := os.ReadDir(dir)
	var names []string
	for _, e := range left {
		names = append(names, e.Name())
	}
	sort.Strings(names)
	t.Logf("reste à la racine : %s", strings.Join(names, ", "))
	// annuler le dernier rangement
	n, err := m.UndoOrganize()
	if err != nil || n != 11 {
		t.Fatalf("annulation : %d %v", n, err)
	}
	if _, err := os.Stat(filepath.Join(dir, "Film vacances.mkv")); err != nil {
		t.Fatal("fichier non remis en place")
	}
	// une analyse refuse un plan forgé : seuls les fichiers du dossier analysé bougent
	outside := filepath.Join(t.TempDir(), "secret.pdf")
	touch(t, outside, time.Hour)
	if done, _, _ := m.ApplyOrganize("", []string{outside}, 10*time.Second); len(done) != 0 {
		t.Fatal("un fichier hors du dossier a été déplacé")
	}
}

func TestAutoOrganize(t *testing.T) {
	m := newTestManager(t)
	dir := m.S.DownloadDir
	touch(t, filepath.Join(dir, "telecharge-par-chrome.mp3"), time.Minute)
	m.autoOrganize() // désactivé par défaut
	if _, err := os.Stat(filepath.Join(dir, "telecharge-par-chrome.mp3")); err != nil {
		t.Fatal("rangé alors que l'option est désactivée")
	}
	m.S.AutoOrganize = true
	m.autoOrganize()
	if _, err := os.Stat(filepath.Join(dir, "Musique", "telecharge-par-chrome.mp3")); err != nil {
		t.Fatal("rangement automatique non effectué")
	}
}

// une installation 1.4 (Téléchargements\Telechargys, Archives, Programmes) passe au nouveau rangement
func TestMigrateLayout(t *testing.T) {
	base := t.TempDir()
	dataDir := filepath.Join(base, "data")
	dl := filepath.Join(base, "Downloads")
	os.MkdirAll(dataDir, 0o755)
	old := persisted{Token: "abc", Settings: defaultSettings(filepath.Join(dl, "Telechargys")), Queues: defaultQueues(),
		Categories: []Category{
			{ID: "video", Name: "Vidéos", Dir: "Vidéos", Exts: []string{"mp4"}},
			{ID: "archive", Name: "Archives", Dir: "Archives", Exts: []string{"zip"}},
			{ID: "program", Name: "Programmes", Dir: "Programmes", Exts: []string{"exe"}},
			{ID: "document", Name: "Documents", Dir: "Documents", Exts: []string{"pdf", "epub"}},
			{ID: "perso", Name: "Mes cours", Dir: "Cours", Exts: []string{"tex"}},
			{ID: "other", Name: "Autres", Dir: ""},
		}}
	old.Settings.SpeedLimit = 123456
	b, _ := json.Marshal(old)
	os.WriteFile(filepath.Join(dataDir, "state.json"), b, 0o600)
	m, err := NewManager(dataDir, dl, "windows")
	if err != nil {
		t.Fatal(err)
	}
	defer m.Shutdown()
	if m.S.DownloadDir != dl || m.S.SpeedLimit != 123456 || m.Token != "abc" {
		t.Fatalf("réglages : %s %d %s", m.S.DownloadDir, m.S.SpeedLimit, m.Token)
	}
	names := map[string]string{}
	for _, c := range m.Cats {
		names[c.ID] = c.Name + "|" + c.Dir
	}
	if names["archive"] != "Compressés|Compressés" || names["program"] != "Logiciels|Logiciels" || names["books"] != "Livres|Livres" || names["perso"] != "Mes cours|Cours" {
		t.Fatalf("catégories : %v", names)
	}
	if m.Cats[len(m.Cats)-1].ID != "other" {
		t.Fatal("« Autres » doit rester en dernier")
	}
	if m.categoryFor("roman.epub") != "books" || m.dirFor("books") != filepath.Join(dl, "Livres") {
		t.Fatal("les livres ne vont pas dans Téléchargements\\Livres")
	}
	// deuxième lancement : rien ne bouge plus (un réglage choisi ensuite est respecté)
	m.S.DownloadDir = filepath.Join(dl, "Telechargys")
	m.Flush()
	m.Shutdown()
	m2, _ := NewManager(dataDir, dl, "windows")
	defer m2.Shutdown()
	if m2.S.DownloadDir != filepath.Join(dl, "Telechargys") || len(m2.Cats) != len(m.Cats) {
		t.Fatal("la mise à niveau a été rejouée")
	}
}

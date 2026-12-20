// Hôte de messagerie native de Telechargys : lancé par le navigateur à la demande de l'extension.
// Il démarre Telechargys s'il est fermé, puis transmet à l'extension le port et le jeton de connexion.
package main

import (
	"bufio"
	"encoding/binary"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"path/filepath"
	"runtime"
	"time"

	"telechargys/engine/core"
)

type request struct {
	Type string `json:"type"`
}

type reply struct {
	OK      bool   `json:"ok"`
	Port    int    `json:"port,omitempty"`
	Token   string `json:"token,omitempty"`
	Version string `json:"version,omitempty"`
	Started bool   `json:"started,omitempty"`
	Error   string `json:"error,omitempty"`
}

// dataDir : même dossier que l'application (mode portable si portable.txt est à côté).
func dataDir(exeDir string) string {
	if d := os.Getenv("TY_DATA"); d != "" {
		return d
	}
	if _, err := os.Stat(filepath.Join(exeDir, "portable.txt")); err == nil {
		return filepath.Join(exeDir, "donnees")
	}
	cfg, _ := os.UserConfigDir()
	return filepath.Join(cfg, "Telechargys", "moteur")
}

func alive(in core.Instance) bool {
	c := &http.Client{Timeout: 1500 * time.Millisecond}
	resp, err := c.Get(fmt.Sprintf("http://127.0.0.1:%d/api/state?token=%s", in.Port, in.Token))
	if err != nil {
		return false
	}
	resp.Body.Close()
	return resp.StatusCode == 200 // le jeton correspond bien à l'appli qui écoute sur ce port
}

func appPath(exeDir string) string {
	if p := os.Getenv("TY_APP"); p != "" {
		return p
	}
	if runtime.GOOS == "windows" {
		return filepath.Join(exeDir, "Telechargys.exe")
	}
	return filepath.Join(exeDir, "telechargys")
}

func hello(exeDir string) reply {
	dir := dataDir(exeDir)
	if in, err := core.ReadInstance(dir); err == nil && alive(in) {
		return reply{OK: true, Port: in.Port, Token: in.Token, Version: in.Version}
	}
	// Telechargys est fermé : on le lance, discrètement, comme IDM
	if err := launch(appPath(exeDir)); err != nil {
		return reply{Error: "impossible de lancer Telechargys : " + err.Error()}
	}
	deadline := time.Now().Add(20 * time.Second)
	for time.Now().Before(deadline) {
		time.Sleep(300 * time.Millisecond)
		if in, err := core.ReadInstance(dir); err == nil && alive(in) {
			return reply{OK: true, Port: in.Port, Token: in.Token, Version: in.Version, Started: true}
		}
	}
	return reply{Error: "Telechargys ne répond pas"}
}

func readMsg(r io.Reader) ([]byte, error) {
	var n uint32
	if err := binary.Read(r, binary.LittleEndian, &n); err != nil {
		return nil, err
	}
	if n > 1<<20 {
		return nil, errors.New("message trop long")
	}
	b := make([]byte, n)
	_, err := io.ReadFull(r, b)
	return b, err
}

func writeMsg(w io.Writer, v any) error {
	b, _ := json.Marshal(v)
	if err := binary.Write(w, binary.LittleEndian, uint32(len(b))); err != nil {
		return err
	}
	_, err := w.Write(b)
	return err
}

func main() {
	exe, _ := os.Executable()
	exeDir := filepath.Dir(exe)
	in := bufio.NewReader(os.Stdin)
	for {
		b, err := readMsg(in)
		if err != nil {
			return // le navigateur a fermé la connexion
		}
		var req request
		json.Unmarshal(b, &req)
		var out reply
		switch req.Type {
		case "hello":
			out = hello(exeDir)
		case "ping":
			out = reply{OK: true, Version: core.Version}
		default:
			out = reply{Error: "demande inconnue"}
		}
		if writeMsg(os.Stdout, out) != nil {
			return
		}
	}
}

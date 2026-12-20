package main

import (
	"os/exec"
	"syscall"
)

const (
	detachedProcess      = 0x00000008
	createNewGroup       = 0x00000200
	createBreakawayFromJ = 0x01000000
	createNoWindow       = 0x08000000
)

// launch démarre Telechargys en dehors du « job » du navigateur : sans cela, Chrome le fermerait avec l'hôte.
func launch(path string) error {
	c := exec.Command(path, "--hidden")
	c.SysProcAttr = &syscall.SysProcAttr{CreationFlags: detachedProcess | createNewGroup | createBreakawayFromJ}
	if err := c.Start(); err == nil {
		return c.Process.Release()
	}
	// le navigateur interdit de sortir de son job : on passe par l'Explorateur, qui lance l'appli de son côté
	e := exec.Command("explorer.exe", path)
	e.SysProcAttr = &syscall.SysProcAttr{CreationFlags: createNoWindow}
	if err := e.Start(); err != nil {
		return err
	}
	return e.Process.Release()
}

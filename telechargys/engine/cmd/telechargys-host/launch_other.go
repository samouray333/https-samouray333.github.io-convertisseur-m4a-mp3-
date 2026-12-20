//go:build !windows

package main

import (
	"os/exec"
	"syscall"
)

func launch(path string) error {
	c := exec.Command(path, "--hidden")
	c.SysProcAttr = &syscall.SysProcAttr{Setsid: true} // survit à la fermeture de l'hôte
	if err := c.Start(); err != nil {
		return err
	}
	return c.Process.Release()
}

// Package web serves the embedded browser workbench.
package web

import (
	"embed"
	"io/fs"
	"net/http"
)

//go:embed static
var content embed.FS

// Handler returns the static workbench handler.
func Handler() http.Handler {
	static, err := fs.Sub(content, "static")
	if err != nil {
		panic("web: embedded static files are missing: " + err.Error())
	}
	return http.FileServer(http.FS(static))
}

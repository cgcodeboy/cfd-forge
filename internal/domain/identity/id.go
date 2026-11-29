// Package identity creates stable identifiers for domain aggregates.
package identity

import (
	"crypto/rand"
	"encoding/hex"
)

// New returns a prefixed random identifier, for example "sim_1f..." or
// "job_9a...". Prefixes keep logs and API responses readable without
// encoding aggregate type in every layer.
func New(prefix string) string {
	var b [16]byte
	if _, err := rand.Read(b[:]); err != nil {
		panic("identity: crypto/rand failed: " + err.Error())
	}
	return prefix + "_" + hex.EncodeToString(b[:])
}

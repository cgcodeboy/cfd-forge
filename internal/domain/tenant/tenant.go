// Package tenant contains the minimal tenant vocabulary used by the local
// control plane. Authentication is intentionally outside this initial slice.
package tenant

import "strings"

const (
	// DefaultID is used when a request does not carry X-Tenant-ID.
	DefaultID = "t-aero"
	// Header is the HTTP header that selects the tenant for a request.
	Header = "X-Tenant-ID"
)

// Normalize returns the supplied tenant or the default tenant.
func Normalize(id string) string {
	id = strings.TrimSpace(id)
	if id == "" {
		return DefaultID
	}
	return id
}

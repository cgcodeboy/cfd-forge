package dto

// ReportTemplateResponse is the Markdown report skeleton for one package.
type ReportTemplateResponse struct {
	Title    string `json:"title"`
	Markdown string `json:"markdown"`
}

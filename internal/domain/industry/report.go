package industry

import (
	"fmt"
	"strings"
)

// ReportTemplate is a package-specific report skeleton. It contains no case
// results; callers fill the KPI section after a run.
type ReportTemplate struct {
	Title    string
	Markdown string
}

func BuildReportTemplate(pkg Package) ReportTemplate {
	var builder strings.Builder
	fmt.Fprintf(&builder, "# %s · 行业报告模板\n\n", pkg.Name)
	fmt.Fprintf(&builder, "## 1. 案例概述\n\n%s\n\n", pkg.Description)
	fmt.Fprintf(&builder, "## 2. 推荐模型\n\n")
	for _, model := range pkg.RecommendedModels {
		fmt.Fprintf(&builder, "- `%s`\n", model)
	}
	fmt.Fprintf(&builder, "\n## 3. 边界预设\n\n- `%s`\n\n", pkg.BoundaryPreset)
	fmt.Fprintf(&builder, "## 4. 行业 KPI\n\n| KPI | 值 | 单位 |\n| --- | --- | --- |\n")
	for _, kpi := range pkg.KPIs {
		fmt.Fprintf(&builder, "| `%s` | 待填 | - |\n", kpi)
	}
	fmt.Fprintf(&builder, "\n## 5. 验证与假设\n\n- 网格无关性：待填\n- 实验/基准对标：待填\n- 适用范围：待填\n")
	return ReportTemplate{Title: pkg.Name + " 报告模板", Markdown: builder.String()}
}

(() => {
  "use strict";

  const state = {
    view: "overview",
    tenant: localStorage.getItem("cfd-forge.tenant") || "t-aero",
    simulations: [],
    jobs: [],
    plugins: [],
    sweeps: [],
    health: false,
    error: "",
    detailJobId: "",
  };

  const $ = (selector) => document.querySelector(selector);
  const view = $("#view");
  const modalBack = $("#modal-back");
  const toastHost = $("#toast-host");

  const STATUS = {
    QUEUED: ["排队", "idle"],
    STAGING: ["准备", "warn"],
    RUNNING: ["运行中", "run"],
    PAUSED: ["已暂停", "warn"],
    FINALIZING: ["收尾", "warn"],
    SUCCEEDED: ["已完成", "ok"],
    FAILED: ["失败", "err"],
    CANCELLED: ["已取消", "idle"],
    READY: ["可提交", "ok"],
    DRAFT: ["草稿", "warn"],
    ERROR: ["需处理", "err"],
  };
  const PACKS = ["外流气动", "叶轮机械", "混合过程", "动力燃烧", "自定义包"];

  function esc(value) {
    return String(value == null ? "" : value).replace(/[&<>"']/g, (ch) => ({
      "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;",
    }[ch]));
  }

  function statusChip(status) {
    const [label, cls] = STATUS[status] || [status || "未知", "idle"];
    return `<span class="chip ${cls}"><span class="dot"></span>${esc(label)}</span>`;
  }

  function progress(job) {
    const cls = job.status === "FAILED" ? "red" : job.status === "SUCCEEDED" ? "green" : job.status === "PAUSED" ? "amber" : "";
    return `<div class="progress ${cls}"><i style="width:${Math.max(0, Math.min(100, job.progress || 0))}%"></i></div>`;
  }

  function fmtRes(value) {
    if (value == null || !Number.isFinite(Number(value))) return "—";
    return Number(value).toExponential(1);
  }

  function relTime(iso) {
    if (!iso) return "—";
    const diff = Math.max(0, Date.now() - new Date(iso).getTime());
    const minutes = Math.floor(diff / 60000);
    if (minutes < 1) return "刚刚";
    if (minutes < 60) return `${minutes} 分钟前`;
    const hours = Math.floor(minutes / 60);
    if (hours < 24) return `${hours} 小时前`;
    return `${Math.floor(hours / 24)} 天前`;
  }

  async function api(path, options = {}) {
    const headers = Object.assign({
      "Content-Type": "application/json",
      "X-Tenant-ID": state.tenant,
    }, options.headers || {});
    const response = await fetch(`/api/v1${path}`, Object.assign({}, options, { headers }));
    if (response.status === 204) return null;
    const body = await response.json().catch(() => ({}));
    if (!response.ok) {
      throw new Error(body.error && body.error.message ? body.error.message : `HTTP ${response.status}`);
    }
    return body;
  }

  async function load(showError = false) {
    try {
      const [health, simulations, jobs, plugins, sweeps] = await Promise.all([
        fetch("/healthz").then((r) => r.json()),
        api("/simulations"),
        api("/jobs?limit=100"),
        api("/plugins"),
        api("/parameter-sweeps"),
      ]);
      state.health = health.status === "ok";
      state.simulations = simulations || [];
      state.jobs = jobs || [];
      state.plugins = plugins || [];
      state.sweeps = sweeps || [];
      state.error = "";
      if (state.detailJobId) refreshDetailModal();
    } catch (error) {
      state.error = error.message;
      if (showError) toast(error.message, true);
    }
    render();
  }

  function render() {
    renderChrome();
    if (state.error && !state.simulations.length) {
      view.innerHTML = `<div class="empty"><h3>无法连接控制面</h3><p>${esc(state.error)}</p><button class="btn primary" data-action="refresh">重试</button></div>`;
      return;
    }
    if (state.view === "overview") view.innerHTML = renderOverview();
    else if (state.view === "simulations") view.innerHTML = renderSimulations();
    else if (state.view === "jobs") view.innerHTML = renderJobs();
    else if (state.view === "sweeps") view.innerHTML = renderSweeps();
    else if (state.view === "plugins") view.innerHTML = renderPlugins();
  }

  function renderChrome() {
    document.querySelectorAll(".nav-item").forEach((item) => {
      item.classList.toggle("on", item.dataset.view === state.view);
    });
    $("#nav-sims").textContent = state.simulations.length;
    $("#nav-jobs").textContent = state.jobs.filter((j) => ["RUNNING", "QUEUED", "STAGING"].includes(j.status)).length;
    $("#nav-sweeps").textContent = state.sweeps.length;
    $("#nav-plugins").textContent = state.plugins.filter((p) => p.enabled).length;
    const titles = { overview: "工程概览", simulations: "模拟", jobs: "作业", sweeps: "参数扫描", plugins: "插件" };
    $("#crumb-title").textContent = titles[state.view] || "工作台";
    $("#crumb-sub").textContent = state.tenant === "t-aero" ? "气动队" : "传热队";
    $("#api-dot").className = `dot ${state.health ? "ok" : "err"}`;
    $("#api-text").textContent = state.health ? "API 在线" : "API 离线";
    $("#rail-dot").className = `dot ${state.health ? "ok" : "err"}`;
    $("#rail-state").textContent = state.health ? "本地服务在线" : "本地服务离线";
    $("#status-tenant").textContent = state.tenant;
    const host = $("#status-host");
    if (host) host.textContent = window.location.host;
    $("#status-time").textContent = new Date().toLocaleTimeString("zh-CN");
    const running = state.jobs.filter((j) => j.status === "RUNNING").length;
    $("#status-engine").textContent = running ? `${running} 个作业运行中` : "空闲";
  }

  function pageHead(eyebrow, title, subtitle, actions = "") {
    return `<div class="page-head"><div><div class="eyebrow">${esc(eyebrow)}</div><h1>${esc(title)}</h1><p class="subtitle">${esc(subtitle)}</p></div><div class="actions">${actions}</div></div>`;
  }

  function heroArt() {
    return `<svg viewBox="0 0 320 160" fill="none" aria-hidden="true">
      <g stroke="#f4d33b" stroke-width="1" opacity=".55">
        <path d="M12 108c40 0 40-28 80-28s40 28 80 28 40-28 80-28 40 28 56 28"/>
        <path d="M12 124c40 0 40-28 80-28s40 28 80 28 40-28 80-28 40 28 56 28" opacity=".45"/>
      </g>
      <path d="M62 92c30-21 60-26 94-25l46 2c19 1 33 7 44 17-21 3-46 5-73 5-38 0-77 2-111 1Z" fill="#1b2029" stroke="#9aa6b5"/>
      <circle cx="246" cy="74" r="2.4" fill="#f4d33b"/>
      <text x="14" y="148" font-family="IBM Plex Mono, monospace" font-size="8" fill="#6d7888">CFD-FORGE / LOCAL ENGINE</text>
    </svg>`;
  }

  function renderOverview() {
    const running = state.jobs.filter((j) => j.status === "RUNNING");
    const completed = state.jobs.filter((j) => j.status === "SUCCEEDED").length;
    const failed = state.jobs.filter((j) => j.status === "FAILED").length;
    const simCards = state.simulations.slice(0, 4).map(simCard).join("");
    const runRows = running.slice(0, 5).map((job) => `
      <div class="run-row"><span class="dot run"></span><div class="main"><b>${esc(job.simulation_name)}</b><span>${job.id} · ${job.progress}% · ${fmtRes(job.residual)}</span></div><button class="btn sm ghost" data-action="job-detail" data-id="${job.id}">详情</button></div>
    `).join("") || `<div class="empty" style="padding:22px"><p>当前没有运行中的作业</p></div>`;
    return `${pageHead("WORKSPACE / OVERVIEW", "工程概览", "本机 Go 控制面 + C++ 数值内核，算力与数据留在本地。", `
      <button class="btn" data-action="refresh">刷新</button>
      <button class="btn primary" data-action="new-sim">新建模拟</button>`)}
      <section class="hero"><div><div class="hero-label">LOCAL PROJECT</div><h2>气动优化 · Aero 2026</h2><p>Go control plane · SQLite metadata · pluggable C++ engine</p>
        <div class="actions"><button class="btn primary" data-action="nav" data-view="simulations">打开模拟</button><button class="btn dark" data-action="nav" data-view="jobs">查看作业</button></div>
        <div class="hero-stats"><div class="hero-stat"><b>${state.simulations.length}</b><span>模拟</span></div><div class="hero-stat"><b>${running.length}</b><span>运行中</span></div><div class="hero-stat"><b>${completed}</b><span>完成</span></div><div class="hero-stat"><b>${failed}</b><span>失败</span></div></div>
      </div><div class="hero-art">${heroArt()}</div></section>
      <div class="kpis">
        <div class="kpi"><span>模拟总数</span><b>${state.simulations.length}</b><small>租户 ${esc(state.tenant)}</small></div>
        <div class="kpi"><span>运行中</span><b>${running.length}</b><small>${state.jobs.filter((j) => j.status === "QUEUED").length} 个排队</small></div>
        <div class="kpi"><span>已完成</span><b>${completed}</b><small>${state.jobs.length} 个作业</small></div>
        <div class="kpi"><span>需要处理</span><b>${failed}</b><small>${failed ? "查看作业日志" : "没有失败作业"}</small></div>
      </div>
      <div class="grid-2">
        <section class="panel"><div class="panel-head">模拟<span class="grow"></span><button class="btn sm ghost" data-action="nav" data-view="simulations">全部</button></div><div class="panel-body"><div class="sim-grid">${simCards || `<div class="empty"><h3>还没有模拟</h3><p>创建第一个 Simulation，然后提交作业。</p><button class="btn primary" data-action="new-sim">新建模拟</button></div>`}</div></div></section>
        <section class="panel"><div class="panel-head">运行中的作业<span class="grow"></span><span class="mono">${running.length}</span></div><div class="panel-body">${runRows}</div></section>
      </div>`;
  }

  function simCard(sim) {
    const active = state.jobs.some((job) => job.simulation_id === sim.id && ["RUNNING", "QUEUED", "STAGING"].includes(job.status));
    return `<article class="sim-card"><div class="top"><span class="chip violet">${esc(sim.pack)}</span><span class="grow"></span>${statusChip(active ? "RUNNING" : sim.status)}</div>
      <h3>${esc(sim.name)}</h3>
      <div class="meta"><span class="mono">${esc(sim.id)}</span><span>${esc(sim.mesh)}</span><span>${sim.cores} 核 · ${esc(sim.backend)}</span></div>
      <div class="foot"><span class="mono" style="font-size:9px;color:var(--faint)">v${sim.version} · ${relTime(sim.created_at)}</span><span class="grow"></span><button class="btn sm primary" data-action="submit-job" data-id="${sim.id}">提交作业</button><button class="btn sm" data-action="delete-sim" data-id="${sim.id}">删除</button></div>
    </article>`;
  }

  function renderSimulations() {
    const cards = state.simulations.map(simCard).join("");
    return `${pageHead("CF-L7-CM / SIMULATION DEFINITIONS", "模拟", "版本化的仿真定义；提交后由引擎执行。", `<button class="btn" data-action="refresh">刷新</button><button class="btn primary" data-action="new-sim">新建模拟</button>`)}
      <section class="panel"><div class="panel-body"><div class="sim-grid">${cards || `<div class="empty"><h3>还没有模拟</h3><p>创建一个 Simulation 开始。</p><button class="btn primary" data-action="new-sim">新建模拟</button></div>`}</div></div></section>`;
  }

  function renderJobs() {
    const rows = state.jobs.map((job) => `
      <tr class="clickable" data-action="job-detail" data-id="${job.id}">
        <td>${statusChip(job.status)}</td>
        <td><div class="cell-main"><b class="mono">${esc(job.id)}</b><span>${esc(job.simulation_name)}</span></div></td>
        <td><div class="cell-main"><b class="mono">${fmtRes(job.residual)}</b><span>残差</span></div></td>
        <td style="min-width:110px">${progress(job)}<div class="mono" style="font-size:9px;color:var(--faint);margin-top:3px">${job.progress}% · ${job.iterations}/${job.max_iterations}</div></td>
        <td><div class="cell-main"><b>${job.status === "RUNNING" ? "刚刚" : relTime(job.updated_at)}</b><span>${job.message || "—"}</span></div></td>
        <td><div class="actions">${jobActions(job)}</div></td>
      </tr>`).join("");
    return `${pageHead("CF-L7-SD / JOB LIFECYCLE", "作业", "提交、暂停、继续、取消与检查点重启。", `<button class="btn" data-action="refresh">刷新</button><button class="btn primary" data-action="nav" data-view="simulations">提交新作业</button>`)}
      <section class="panel"><div class="panel-head">作业列表<span class="grow"></span><span class="mono">${state.jobs.length}</span></div><div class="table-wrap"><table><thead><tr><th>状态</th><th>作业</th><th>残差</th><th>进度</th><th>更新</th><th></th></tr></thead><tbody>${rows || `<tr><td colspan="6"><div class="empty"><h3>还没有作业</h3><p>从模拟页提交第一个作业。</p></div></td></tr>`}</tbody></table></div></section>`;
  }

  function jobActions(job) {
    const buttons = [];
    if (job.status === "RUNNING") buttons.push(`<button class="btn sm" data-action="pause-job" data-id="${job.id}">暂停</button>`);
    if (job.status === "PAUSED") buttons.push(`<button class="btn sm" data-action="resume-job" data-id="${job.id}">继续</button>`);
    if (["RUNNING", "QUEUED", "STAGING", "PAUSED", "FINALIZING"].includes(job.status)) buttons.push(`<button class="btn sm danger" data-action="cancel-job" data-id="${job.id}">取消</button>`);
    if (["SUCCEEDED", "FAILED", "CANCELLED"].includes(job.status)) buttons.push(`<button class="btn sm" data-action="restart-job" data-id="${job.id}">重启</button>`);
    buttons.push(`<button class="btn sm ghost" data-action="job-detail" data-id="${job.id}">日志</button>`);
    return buttons.join("");
  }

  function renderSweeps() {
    const options = state.simulations.map((sim) => `<option value="${sim.id}">${esc(sim.name)} · ${esc(sim.pack)}</option>`).join("");
    const rows = state.sweeps.map((sweep) => `
      <tr><td><div class="cell-main"><b>${esc(sweep.name)}</b><span class="mono">${esc(sweep.id)}</span></div></td><td>${esc(sweep.parameter)} = ${esc(sweep.values.join(", "))}</td><td>${statusChip(sweep.status === "DONE" ? "SUCCEEDED" : sweep.status === "RUNNING" ? "RUNNING" : sweep.status === "FAILED" ? "FAILED" : "QUEUED")}</td><td class="mono">${sweep.job_ids.length} 个作业</td><td class="actions"><button class="btn sm primary" data-action="run-sweep" data-id="${sweep.id}" ${sweep.status === "RUNNING" || sweep.status === "DONE" ? "disabled" : ""}>运行</button></td></tr>`).join("");
    return `${pageHead("CF-L7-PE / PARAMETER SWEEP", "参数扫描", "一次展开多个设计点；每个设计点是一个独立 Job。", `<button class="btn" data-action="refresh">刷新</button>`)}
      <div class="grid-2"><section class="panel"><div class="panel-head">新建扫描</div><div class="panel-body"><form class="form-row" id="sweep-form">
        <div class="field"><label>基础模拟</label><select class="input" name="simulation_id">${options || "<option value=''>先创建模拟</option>"}</select></div>
        <div class="form-row two"><div class="field"><label>名称</label><input class="input" name="name" value="aoa_sweep" /></div><div class="field"><label>参数</label><input class="input" name="parameter" value="aoa" /></div></div>
        <div class="field"><label>设计点（逗号分隔）</label><input class="input" name="values" value="-2, 0, 2, 4, 6" /></div>
        <button class="btn primary" type="submit">创建扫描</button>
      </form></div></section>
      <section class="panel"><div class="panel-head">扫描列表<span class="grow"></span><span class="mono">${state.sweeps.length}</span></div><div class="table-wrap"><table><thead><tr><th>扫描</th><th>设计点</th><th>状态</th><th>作业</th><th></th></tr></thead><tbody>${rows || `<tr><td colspan="5"><div class="empty"><h3>还没有扫描</h3><p>在左侧创建第一个参数扫描。</p></div></td></tr>`}</tbody></table></div></section></div>`;
  }

  function renderPlugins() {
    const rows = state.plugins.map((plugin) => `
      <tr><td><div class="cell-main"><b>${esc(plugin.name)}</b><span class="mono">${esc(plugin.id)}</span></div></td><td><span class="chip violet">${esc(plugin.layer)}</span></td><td class="mono">${esc(plugin.version)}</td><td class="mono">${esc(plugin.abi)}</td><td>${plugin.signed ? '<span class="chip ok">已签名</span>' : '<span class="chip warn">未签名</span>'}</td><td>${plugin.enabled ? '<span class="chip ok"><span class="dot"></span>已启用</span>' : '<span class="chip idle">已禁用</span>'}</td><td class="actions"><button class="btn sm" data-action="toggle-plugin" data-id="${plugin.id}" data-enabled="${plugin.enabled}">${plugin.enabled ? "禁用" : "启用"}</button></td></tr>`).join("");
    return `${pageHead("CF-L7-PL / PLUGIN REGISTRY", "插件", "ABI 1.2 元数据；动态库由引擎加载。", `<button class="btn" data-action="refresh">刷新</button><button class="btn primary" data-action="install-sample-plugin">注册示例插件</button>`)}
      <section class="panel"><div class="panel-head">已安装插件<span class="grow"></span><span class="mono">${state.plugins.length}</span></div><div class="table-wrap"><table><thead><tr><th>插件</th><th>层</th><th>版本</th><th>ABI</th><th>签名</th><th>状态</th><th></th></tr></thead><tbody>${rows || `<tr><td colspan="7"><div class="empty"><h3>还没有插件</h3><p>注册示例插件查看元数据流程。</p></div></td></tr>`}</tbody></table></div></section>`;
  }

  function toast(message, isError = false) {
    const element = document.createElement("div");
    element.className = `toast${isError ? " err" : ""}`;
    element.textContent = message;
    toastHost.appendChild(element);
    setTimeout(() => element.remove(), 4200);
  }

  function closeModal() {
    modalBack.classList.remove("show");
    modalBack.setAttribute("aria-hidden", "true");
    modalBack.innerHTML = "";
    state.detailJobId = "";
  }

  function openModal({ title, subtitle = "", body, footer = "", wide = false }) {
    modalBack.innerHTML = `<div class="modal ${wide ? "wide" : ""}" role="dialog" aria-modal="true"><div class="modal-head"><div class="grow"><h3>${esc(title)}</h3>${subtitle ? `<p>${esc(subtitle)}</p>` : ""}</div><button class="icon-btn" data-action="close-modal" aria-label="关闭">×</button></div><div class="modal-body">${body}</div><div class="modal-foot">${footer}</div></div>`;
    modalBack.classList.add("show");
    modalBack.setAttribute("aria-hidden", "false");
  }

  function openFormModal({ title, subtitle, fields, submitLabel, onSubmit, wide = false }) {
    openModal({
      title,
      subtitle,
      wide,
      body: `<form id="modal-form" class="form-row">${fields}</form>`,
      footer: `<button class="btn" data-action="close-modal" type="button">取消</button><button class="btn primary" form="modal-form" type="submit">${esc(submitLabel)}</button>`,
    });
    $("#modal-form").addEventListener("submit", async (event) => {
      event.preventDefault();
      try {
        await onSubmit(new FormData(event.currentTarget));
        closeModal();
        await load(true);
      } catch (error) {
        toast(error.message, true);
      }
    });
  }

  function openNewSimulation() {
    openFormModal({
      title: "新建模拟",
      subtitle: "初始版本只记录仿真定义；网格/物理/边界编辑器在下一步接入。",
      fields: `
        <div class="field"><label>名称</label><input class="input" name="name" value="wing_new" required /></div>
        <div class="form-row two"><div class="field"><label>行业包</label><select class="input" name="pack">${PACKS.map((p) => `<option>${p}</option>`).join("")}</select></div><div class="field"><label>网格</label><input class="input" name="mesh" value="2.4M hex" /></div></div>
        <div class="form-row two"><div class="field"><label>核数</label><input class="input" type="number" name="cores" value="512" min="1" /></div><div class="field"><label>后端</label><select class="input" name="backend"><option>CPU</option><option>GPU</option></select></div></div>`,
      submitLabel: "创建",
      onSubmit: async (data) => {
        await api("/simulations", { method: "POST", body: JSON.stringify({
          name: data.get("name"), pack: data.get("pack"), mesh: data.get("mesh"), cores: Number(data.get("cores")), backend: data.get("backend"),
        }) });
        toast("模拟已创建");
      },
    });
  }

  function openJobDetail(job) {
    state.detailJobId = job.id;
    const logs = (job.logs || []).join("\n");
    openModal({
      title: `${job.id}`,
      subtitle: `${job.simulation_name} · ${job.iterations}/${job.max_iterations} 次外迭代`,
      wide: true,
      body: `<div id="job-detail-body">${jobDetailBody(job)}<div class="logs">${esc(logs) || "暂无日志"}</div></div>`,
      footer: `<button class="btn" data-action="close-modal">关闭</button>${jobActions(job)}`,
    });
  }

  function jobDetailBody(job) {
    return `<div class="kpis" style="grid-template-columns:repeat(4,1fr);margin:0 0 12px"><div class="kpi"><span>状态</span><b style="font-size:14px">${esc((STATUS[job.status] || [job.status])[0])}</b></div><div class="kpi"><span>残差</span><b style="font-size:16px">${fmtRes(job.residual)}</b></div><div class="kpi"><span>进度</span><b style="font-size:16px">${job.progress}%</b></div><div class="kpi"><span>迭代</span><b style="font-size:16px">${job.iterations}</b></div></div>`;
  }

  function refreshDetailModal() {
    const job = state.jobs.find((item) => item.id === state.detailJobId);
    if (!job) return;
    const body = $("#job-detail-body");
    if (body) {
      const logs = (job.logs || []).join("\n");
      body.innerHTML = `${jobDetailBody(job)}<div class="logs">${esc(logs) || "暂无日志"}</div>`;
    }
  }

  async function runAction(action, element) {
    const id = element.dataset.id;
    try {
      if (action === "submit-job") {
        await api(`/simulations/${id}/jobs`, { method: "POST", body: JSON.stringify({ max_iterations: 300 }) });
        toast("作业已提交");
      } else if (action === "pause-job") {
        await api(`/jobs/${id}/pause`, { method: "POST" });
        toast("作业已暂停");
      } else if (action === "resume-job") {
        await api(`/jobs/${id}/resume`, { method: "POST" });
        toast("作业已继续");
      } else if (action === "cancel-job") {
        await api(`/jobs/${id}/cancel`, { method: "POST" });
        toast("作业已取消");
      } else if (action === "restart-job") {
        await api(`/jobs/${id}/restart`, { method: "POST" });
        toast("已创建重启作业");
      } else if (action === "delete-sim") {
        if (!confirm("删除这个模拟？活动作业会阻止删除。")) return;
        await api(`/simulations/${id}`, { method: "DELETE" });
        toast("模拟已删除");
      } else if (action === "toggle-plugin") {
        const enabled = element.dataset.enabled === "true";
        await api(`/plugins/${id}/${enabled ? "disable" : "enable"}`, { method: "POST" });
        toast(enabled ? "插件已禁用" : "插件已启用");
      } else if (action === "run-sweep") {
        await api(`/parameter-sweeps/${id}/run`, { method: "POST" });
        toast("参数扫描已运行");
      } else if (action === "install-sample-plugin") {
        await api("/plugins", { method: "POST", body: JSON.stringify({
          id: "cfd.heat.source", name: "Volumetric heat source", version: "0.1.0", layer: "L4", abi: "1.2", signed: true, description: "示例体热源插件",
        }) });
        toast("示例插件已注册");
      } else {
        return false;
      }
      await load(true);
      return true;
    } catch (error) {
      toast(error.message, true);
      return true;
    }
  }

  document.addEventListener("click", (event) => {
    const target = event.target.closest("[data-action]");
    if (!target) return;
    const action = target.dataset.action;
    if (action === "nav") {
      state.view = target.dataset.view;
      state.detailJobId = "";
      render();
      return;
    }
    if (action === "refresh") { load(true); return; }
    if (action === "new-sim") { openNewSimulation(); return; }
    if (action === "close-modal") { closeModal(); return; }
    if (action === "job-detail") {
      const job = state.jobs.find((item) => item.id === target.dataset.id);
      if (job) openJobDetail(job);
      return;
    }
    runAction(action, target);
  });

  document.addEventListener("submit", async (event) => {
    if (event.target.id !== "sweep-form") return;
    event.preventDefault();
    const data = new FormData(event.target);
    try {
      await api("/parameter-sweeps", { method: "POST", body: JSON.stringify({
        simulation_id: data.get("simulation_id"),
        name: data.get("name"),
        parameter: data.get("parameter"),
        values: String(data.get("values")).split(",").map((value) => value.trim()).filter(Boolean),
      }) });
      toast("参数扫描已创建");
      await load(true);
    } catch (error) {
      toast(error.message, true);
    }
  });

  modalBack.addEventListener("click", (event) => {
    if (event.target === modalBack) closeModal();
  });
  document.addEventListener("keydown", (event) => {
    if (event.key === "Escape") closeModal();
  });
  $("#tenant").addEventListener("change", (event) => {
    state.tenant = event.target.value;
    localStorage.setItem("cfd-forge.tenant", state.tenant);
    load(true);
  });
  $("#tenant").value = state.tenant;

  load();
  setInterval(() => {
    if (!document.hidden && !modalBack.classList.contains("show")) load();
  }, 1800);
  setInterval(() => {
    $("#status-time").textContent = new Date().toLocaleTimeString("zh-CN");
  }, 1000);
})();

const app = document.querySelector("#app");
const dialog = document.querySelector("#formDialog");
const form = document.querySelector("#formElement");
let currentPage = "dashboard";

const PUBLIC_DEMO = location.hostname.endsWith(".vercel.app");
const DEMO_STORE_KEY = "kostrack-public-demo-v1";

function isoDate(date) {
  const year = date.getFullYear();
  const month = String(date.getMonth() + 1).padStart(2, "0");
  const day = String(date.getDate()).padStart(2, "0");
  return `${year}-${month}-${day}`;
}

function isValidIsoDate(value) {
  if (!/^\d{4}-\d{2}-\d{2}$/.test(value)) return false;
  const date = new Date(`${value}T12:00:00`);
  return !Number.isNaN(date.valueOf()) && isoDate(date) === value;
}

function shiftDate(value, months) {
  const date = new Date(`${value}T12:00:00`);
  const day = date.getDate();
  date.setDate(1);
  date.setMonth(date.getMonth() + months);
  date.setDate(Math.min(day, new Date(date.getFullYear(), date.getMonth() + 1, 0).getDate()));
  return isoDate(date);
}

function invoiceStatus(dueDate) {
  const due = new Date(`${dueDate}T00:00:00`);
  const today = new Date();
  today.setHours(0, 0, 0, 0);
  const days = Math.round((due - today) / 86400000);
  if (days < 0) return "OVERDUE";
  if (days === 0) return "DUE_TODAY";
  return days <= 7 ? "DUE_SOON" : "UPCOMING";
}

function createDemoStore() {
  const today = new Date();
  const priorStart = new Date(today.getFullYear(), today.getMonth() - 1, 1, 12);
  const priorEnd = new Date(today.getFullYear(), today.getMonth(), 0, 12);
  const currentStart = new Date(today.getFullYear(), today.getMonth(), 1, 12);
  const currentEnd = new Date(today.getFullYear(), today.getMonth() + 1, 0, 12);
  const nextDue = new Date(today);
  nextDue.setDate(nextDue.getDate() + 5);
  const startDate = isoDate(priorStart);
  const priorEndDate = isoDate(priorEnd);
  const currentStartDate = isoDate(currentStart);
  const currentEndDate = isoDate(currentEnd);
  const nextDueDate = isoDate(nextDue);

  return {
    rooms: [
      { id: 1, name: "A-101", monthly_price: 800000, status: "OCCUPIED", description: "Kamar lantai satu" },
      { id: 2, name: "A-102", monthly_price: 850000, status: "EMPTY", description: "Kamar lantai satu" },
      { id: 3, name: "B-201", monthly_price: 1200000, status: "EMPTY", description: "Kamar lantai dua" }
    ],
    tenants: [
      { id: 1, full_name: "Penghuni Demo", phone: "08xx-xxx-xxxx", status: "ACTIVE", room_name: "A-101", room_id: 1, start_date: startDate, duration_months: 1, rent_price: 800000 }
    ],
    invoices: [
      { id: 1, tenant_id: 1, room_id: 1, tenant: "Penghuni Demo", room: "A-101", period_start: startDate, period_end: priorEndDate, due_date: startDate, amount: 800000, status: "PAID" },
      { id: 2, tenant_id: 1, room_id: 1, tenant: "Penghuni Demo", room: "A-101", period_start: currentStartDate, period_end: currentEndDate, due_date: nextDueDate, amount: 800000, status: invoiceStatus(nextDueDate) }
    ],
    payments: [
      { id: 1, invoice_id: 1, tenant_id: 1, tenant: "Penghuni Demo", room: "A-101", period_start: startDate, period_end: priorEndDate, amount: 800000, paid_at: priorEndDate, method: "TRANSFER", status: "COMPLETED" }
    ],
    nextRoomId: 4,
    nextTenantId: 2,
    nextInvoiceId: 3,
    nextPaymentId: 2
  };
}

function getDemoStore() {
  const saved = localStorage.getItem(DEMO_STORE_KEY);
  if (saved === null) {
    const store = createDemoStore();
    localStorage.setItem(DEMO_STORE_KEY, JSON.stringify(store));
    return store;
  }

  let store;
  try {
    store = JSON.parse(saved);
  } catch {
    throw new Error("Data demo di browser ini rusak. Hapus penyimpanan situs untuk memulai ulang.");
  }
  if (!store || !Array.isArray(store.rooms) || !Array.isArray(store.tenants) ||
      !Array.isArray(store.invoices) || !Array.isArray(store.payments)) {
    throw new Error("Data demo di browser ini tidak valid. Hapus penyimpanan situs untuk memulai ulang.");
  }
  return store;
}

function saveDemoStore(store) {
  localStorage.setItem(DEMO_STORE_KEY, JSON.stringify(store));
}

function demoApi(path, options) {
  const method = options.method || "GET";
  const route = path.split("?")[0];
  const body = options.body ? JSON.parse(options.body) : {};
  const store = getDemoStore();

  store.invoices.forEach(invoice => {
    if (invoice.status !== "PAID") invoice.status = invoiceStatus(invoice.due_date);
  });

  if (route === "/api/dashboard" && method === "GET") {
    const occupied = store.rooms.filter(room => room.status === "OCCUPIED").length;
    const unpaid = store.invoices.filter(invoice => invoice.status !== "PAID")
      .sort((a, b) => a.due_date.localeCompare(b.due_date));
    const completed = store.payments.filter(payment => payment.status === "COMPLETED")
      .sort((a, b) => b.paid_at.localeCompare(a.paid_at));
    saveDemoStore(store);
    return {
      success: true,
      total_rooms: store.rooms.length,
      occupied_rooms: occupied,
      empty_rooms: store.rooms.length - occupied,
      active_tenants: store.tenants.filter(tenant => tenant.status === "ACTIVE").length,
      upcoming_invoices: unpaid.filter(invoice => invoice.status === "UPCOMING").length,
      due_soon: unpaid.filter(invoice => invoice.status === "DUE_SOON").length,
      due_today: unpaid.filter(invoice => invoice.status === "DUE_TODAY").length,
      overdue: unpaid.filter(invoice => invoice.status === "OVERDUE").length,
      total_income: completed.reduce((sum, payment) => sum + payment.amount, 0),
      closest_invoices: unpaid.slice(0, 5),
      recent_payments: completed.slice(0, 5)
    };
  }

  if (route === "/api/reports" && method === "GET") {
    const completed = store.payments.filter(payment => payment.status === "COMPLETED");
    const monthly = new Map();
    completed.forEach(payment => {
      const month = payment.paid_at.slice(0, 7);
      const record = monthly.get(month) || { month, income: 0, count: 0 };
      record.income += payment.amount;
      record.count += 1;
      monthly.set(month, record);
    });
    saveDemoStore(store);
    return {
      success: true,
      total_income: completed.reduce((sum, payment) => sum + payment.amount, 0),
      paid_count: completed.length,
      pending_count: store.invoices.filter(invoice => invoice.status !== "PAID").length,
      overdue_count: store.invoices.filter(invoice => invoice.status === "OVERDUE").length,
      monthly: Array.from(monthly.values()).sort((a, b) => a.month.localeCompare(b.month))
    };
  }

  if (route === "/api/rooms" && method === "GET") {
    return { success: true, data: store.rooms };
  }
  if (route === "/api/rooms" && method === "POST") {
    const name = String(body.name || "").trim();
    const price = Number(body.monthly_price);
    if (!name || !Number.isFinite(price) || price < 0 ||
        store.rooms.some(room => room.name.toLowerCase() === name.toLowerCase())) {
      throw new Error("Nama unit harus unik dan harga sewa valid.");
    }
    store.rooms.push({
      id: store.nextRoomId++,
      name,
      monthly_price: price,
      status: "EMPTY",
      description: String(body.description || "")
    });
    saveDemoStore(store);
    return { success: true, message: "Unit berhasil ditambahkan" };
  }
  if (route.startsWith("/api/rooms/")) {
    const id = Number(route.split("/").pop());
    const room = store.rooms.find(item => item.id === id);
    if (!room) throw new Error("Unit tidak ditemukan.");
    if (method === "PUT") {
      const name = String(body.name || "").trim();
      const price = Number(body.monthly_price);
      if (!name || !Number.isFinite(price) || price < 0 ||
          store.rooms.some(item => item.id !== id && item.name.toLowerCase() === name.toLowerCase())) {
        throw new Error("Nama unit harus unik dan harga sewa valid.");
      }
      room.name = name;
      room.monthly_price = price;
      room.description = String(body.description || "");
      store.tenants.filter(tenant => tenant.room_id === id).forEach(tenant => { tenant.room_name = name; });
      store.invoices.filter(invoice => invoice.room_id === id).forEach(invoice => { invoice.room = name; });
      store.payments.filter(payment => payment.room_id === id).forEach(payment => { payment.room = name; });
      saveDemoStore(store);
      return { success: true, message: "Unit berhasil diperbarui" };
    }
    if (method === "DELETE") {
      if (store.tenants.some(tenant => tenant.room_id === id)) {
        throw new Error("Unit masih memiliki riwayat penghuni dan tidak dapat dihapus.");
      }
      store.rooms = store.rooms.filter(item => item.id !== id);
      saveDemoStore(store);
      return { success: true, message: "Unit berhasil dihapus" };
    }
  }

  if (route === "/api/tenants" && method === "GET") {
    return { success: true, data: store.tenants };
  }
  if (route === "/api/tenants" && method === "POST") {
    const roomId = Number(body.room_id);
    const duration = Number(body.duration_months);
    const rent = Number(body.rent_price);
    const room = store.rooms.find(item => item.id === roomId && item.status === "EMPTY");
    if (!String(body.full_name || "").trim() || !String(body.phone || "").trim() ||
        !room || !isValidIsoDate(String(body.start_date || "")) ||
        ![1, 3, 6, 12].includes(duration) ||
        !Number.isFinite(rent) || rent < 0) {
      throw new Error("Data penghuni tidak valid atau unit tidak tersedia.");
    }
    const tenantId = store.nextTenantId++;
    const startDate = String(body.start_date);
    const endDate = shiftDate(startDate, duration);
    const tenant = {
      id: tenantId,
      full_name: String(body.full_name).trim(),
      phone: String(body.phone).trim(),
      status: "ACTIVE",
      room_name: room.name,
      room_id: room.id,
      start_date: startDate,
      duration_months: duration,
      rent_price: rent
    };
    store.tenants.push(tenant);
    room.status = "OCCUPIED";
    store.invoices.push({
      id: store.nextInvoiceId++,
      tenant_id: tenantId,
      room_id: room.id,
      tenant: tenant.full_name,
      room: room.name,
      period_start: startDate,
      period_end: endDate,
      due_date: startDate,
      amount: rent,
      status: invoiceStatus(startDate)
    });
    saveDemoStore(store);
    return { success: true, message: "Penghuni berhasil ditambahkan", tenant_id: tenantId };
  }
  if (route.startsWith("/api/tenants/") && method === "DELETE") {
    const id = Number(route.split("/").pop());
    const tenant = store.tenants.find(item => item.id === id && item.status === "ACTIVE");
    if (!tenant) throw new Error("Penghuni aktif tidak ditemukan.");
    tenant.status = "INACTIVE";
    const room = store.rooms.find(item => item.id === tenant.room_id);
    if (room) room.status = "EMPTY";
    saveDemoStore(store);
    return { success: true, message: "Penghuni berhasil dinonaktifkan" };
  }

  if (route === "/api/invoices" && method === "GET") {
    return { success: true, data: store.invoices };
  }
  if (route === "/api/payments" && method === "GET") {
    return { success: true, data: store.payments };
  }
  if (route === "/api/payments" && method === "POST") {
    const invoice = store.invoices.find(item => item.id === Number(body.invoice_id));
    const amount = Number(body.amount);
    const paidDate = String(body.paid_at || "");
    const methodName = String(body.method || "");
    if (!invoice || invoice.status === "PAID" || amount !== invoice.amount ||
        !isValidIsoDate(paidDate) ||
        !["CASH", "TRANSFER"].includes(methodName)) {
      throw new Error("Pembayaran tidak valid, tagihan lunas, atau jumlah tidak sesuai.");
    }
    invoice.status = "PAID";
    const payment = {
      id: store.nextPaymentId++,
      invoice_id: invoice.id,
      tenant_id: invoice.tenant_id,
      tenant: invoice.tenant,
      room: invoice.room,
      room_id: invoice.room_id,
      period_start: invoice.period_start,
      period_end: invoice.period_end,
      amount,
      paid_at: paidDate,
      method: methodName,
      status: "COMPLETED"
    };
    store.payments.push(payment);
    saveDemoStore(store);
    return { success: true, message: "Pembayaran berhasil dicatat", payment_id: payment.id };
  }

  throw new Error(`Demo API tidak mendukung ${method} ${route}.`);
}

const api = async (path, options = {}) => {
  if (PUBLIC_DEMO) return demoApi(path, options);
  const response = await fetch(path, {
    headers: { "Content-Type": "application/json", ...(options.headers || {}) },
    ...options
  });
  const data = await response.json();
  if (!response.ok || data.success === false) throw new Error(data.message || "Permintaan gagal");
  return data;
};

const rupiah = value => new Intl.NumberFormat("id-ID", {
  style: "currency", currency: "IDR", maximumFractionDigits: 0
}).format(value || 0);

function toast(message) {
  const element = document.querySelector("#toast");
  element.textContent = message;
  element.classList.add("show");
  setTimeout(() => element.classList.remove("show"), 2600);
}

function badge(value) {
  const text = String(value || "").replace(/_/g, " ");
  return `<span class="badge ${String(value).toLowerCase()}">${text}</span>`;
}

async function renderDashboard() {
  app.innerHTML = `<div class="page-head"><div><div class="eyebrow">Dashboard</div><h1>Ringkasan Operasional</h1></div></div><div class="empty loading-state"><span class="spinner"></span>Memuat data operasional...</div>`;
  const [data, reports] = await Promise.all([api("/api/dashboard"), api("/api/reports")]);
  const occupancy = data.total_rooms ? Math.round((data.occupied_rooms / data.total_rooms) * 100) : 0;
  const chart = cashFlowChart(reports.monthly);
  app.innerHTML = `
    <div class="page-head dashboard-head">
      <div><div class="eyebrow">Dashboard</div><h1>Ringkasan Operasional</h1></div>
      <div class="head-actions">
        <select class="input period-select" aria-label="Periode laporan"><option>Bulan Ini</option><option>3 Bulan</option><option>6 Bulan</option></select>
        <button class="button primary" id="quickAdd">+ Akses Cepat</button>
      </div>
    </div>
    <section class="cards primary-cards">
      ${premiumStat("Total Pemasukan", rupiah(data.total_income), "Pemasukan yang telah diterima", "income", "Rp", data.total_income ? "+ Aktif" : "Belum ada")}
      ${premiumStat("Biaya Pengeluaran", "Rp 0", "Belum ada pengeluaran tercatat", "expense", "↓", "0")}
      ${premiumStat("Sisa Saldo", rupiah(data.total_income), "Pemasukan dikurangi pengeluaran", "balance", "≈", `${occupancy}% terisi`)}
      ${premiumStat("Deposit Ditahan", "Rp 0", "Belum ada deposit tercatat", "deposit", "◇", "0 deposit")}
    </section>
    <section class="cards metric-cards">
      ${metricCard("Total Unit", data.total_rooms, "Properti", "building")}
      ${metricCard("Unit Terisi", data.occupied_rooms, "Unit aktif", "room")}
      ${metricCard("Unit Kosong", data.empty_rooms, "Siap disewakan", "key")}
      ${metricCard("Penghuni Aktif", data.active_tenants, "Orang", "people")}
    </section>
    <section class="insight-card">
      <span class="insight-icon">◎</span>
      <div><strong>Analisis Operasional</strong><p>Tingkat hunian saat ini ${occupancy}%. Terdapat ${data.empty_rooms} unit kosong dan ${data.overdue} tagihan terlambat yang perlu ditindaklanjuti.</p></div>
    </section>
    <div class="dashboard-grid">
      <section class="panel chart-panel">
        <div class="panel-head"><div><h3>Grafik Arus Kas</h3><span class="panel-subtitle">Pemasukan tercatat berdasarkan periode</span></div>
          <div class="chart-legend"><span><i class="legend-dot income-dot"></i>Pemasukan</span></div>
        </div>
        ${chart}
      </section>
      <section class="panel due-panel">
        <div class="panel-head"><h3>Akan Segera Jatuh Tempo</h3><span class="count-chip">${data.closest_invoices.length} tagihan</span></div>
        ${invoiceDueList(data.closest_invoices)}
      </section>
    </div>
    <div class="dashboard-grid lower-grid">
      <section class="panel"><div class="panel-head"><h3>Tagihan Terdekat</h3><button class="text-button" data-go="payments">Lihat semua</button></div>
        ${table(["Penghuni","Unit","Jatuh Tempo","Jumlah","Status"], data.closest_invoices.map(i =>
          [i.tenant,i.room,i.due_date,rupiah(i.amount),badge(i.status)]))}
      </section>
      <section class="panel"><div class="panel-head"><h3>Aktivitas Pembayaran</h3><button class="text-button" data-go="history">Riwayat</button></div>
        ${recentPaymentList(data.recent_payments)}
      </section>
    </div>`;
  document.querySelector("#quickAdd").onclick = () => openQuickMenu();
  document.querySelectorAll("[data-go]").forEach(button => button.onclick = () => {
    location.hash = button.dataset.go;
  });
}

function premiumStat(label, value, note, tone, icon, detail) {
  return `<article class="card premium-stat ${tone}">
    <div class="premium-icon">${icon}</div>
    <div class="stat-content"><div class="stat-label">${label}</div><div class="stat-value">${value}</div><div class="stat-note">${note}</div></div>
    <div class="stat-detail">${detail}</div>
  </article>`;
}

function metricCard(label, value, note, icon) {
  const icons = { building:"▦", room:"▣", key:"◇", people:"♙" };
  return `<article class="card metric-card"><div class="metric-icon">${icons[icon] || "•"}</div><div><div class="metric-label">${label}</div><div class="metric-value">${value}</div><div class="metric-note">${note}</div></div></article>`;
}

function cashFlowChart(monthly) {
  const values = monthly && monthly.length ? monthly.slice(-6).map(m => m.income) : [0];
  const labels = monthly && monthly.length ? monthly.slice(-6).map(m => m.month) : ["Belum ada"];
  const max = Math.max(...values, 1);
  const width = 680, height = 230, left = 52, right = 18, top = 18, bottom = 34;
  const plotW = width - left - right, plotH = height - top - bottom;
  const points = values.map((v, i) => {
    const x = left + (values.length === 1 ? plotW / 2 : i * plotW / (values.length - 1));
    const y = top + plotH - (v / max * plotH);
    return [x, y];
  });
  const line = points.map((p,i) => `${i ? "L":"M"} ${p[0].toFixed(1)} ${p[1].toFixed(1)}`).join(" ");
  const area = points.length ? `M ${points[0][0]} ${top + plotH} ${line.replace("M ","L ").replace(/^L/, "L")} L ${points[points.length-1][0]} ${top + plotH} Z` : "";
  const grid = [0,1,2,3,4].map(i => {
    const y = top + i * plotH / 4;
    const val = Math.round(max - i * max / 4);
    return `<line x1="${left}" y1="${y}" x2="${width-right}" y2="${y}" class="chart-grid"/><text x="${left-10}" y="${y+4}" text-anchor="end" class="chart-y">${compactRupiah(val)}</text>`;
  }).join("");
  const dots = points.map((p,i) => `<circle cx="${p[0]}" cy="${p[1]}" r="4" class="chart-dot"><title>${labels[i]}: ${rupiah(values[i])}</title></circle>`).join("");
  const xlabels = points.map((p,i) => `<text x="${p[0]}" y="${height-8}" text-anchor="middle" class="chart-x">${shortMonth(labels[i])}</text>`).join("");
  return `<div class="chart-wrap"><svg viewBox="0 0 ${width} ${height}" role="img" aria-label="Grafik pemasukan bulanan">${grid}<path d="${area}" class="chart-area"/><path d="${line}" class="chart-line"/><g>${dots}</g>${xlabels}</svg></div>`;
}

function compactRupiah(value) {
  if (value >= 1000000) return `${(value/1000000).toFixed(1)} jt`;
  if (value >= 1000) return `${Math.round(value/1000)} rb`;
  return value ? String(value) : "0";
}

function shortMonth(value) {
  if (!value || value.length < 7) return value;
  const names = ["Jan","Feb","Mar","Apr","Mei","Jun","Jul","Agu","Sep","Okt","Nov","Des"];
  const month = Number(value.slice(5,7)) - 1;
  return names[month] || value;
}

function invoiceDueList(invoices) {
  if (!invoices.length) return `<div class="empty">Tidak ada tagihan mendekat</div>`;
  return `<div class="due-list">${invoices.map(i => `
    <button class="due-item" data-invoice-id="${i.id}">
      <span class="due-avatar">${initials(i.tenant)}</span>
      <span class="due-info"><strong>${i.tenant}</strong><small>Unit ${i.room} · Jatuh tempo ${formatDate(i.due_date)}</small></span>
      <span class="due-status ${String(i.status).toLowerCase()}">${badge(i.status)}</span>
    </button>`).join("")}</div>`;
}

function recentPaymentList(payments) {
  if (!payments.length) return `<div class="empty">Belum ada transaksi pembayaran</div>`;
  return `<div class="activity-list">${payments.map(p => `
    <div class="activity-item"><span class="activity-icon">Rp</span><span class="activity-info"><strong>${p.tenant}</strong><small>Unit ${p.room} · ${p.method}</small></span><span class="activity-amount"><strong>${rupiah(p.amount)}</strong><small>${formatDate(p.paid_at)}</small></span></div>`).join("")}</div>`;
}

function initials(name) {
  return String(name || "?").split(" ").slice(0,2).map(part => part[0]).join("").toUpperCase();
}

function formatDate(value) {
  if (!value) return "-";
  const date = new Date(`${value}T12:00:00`);
  if (Number.isNaN(date.valueOf())) return value;
  return new Intl.DateTimeFormat("id-ID", { day:"2-digit", month:"short", year:"numeric" }).format(date);
}

function openQuickMenu() {
  document.querySelector("#dialogTitle").textContent = "Akses Cepat";
  document.querySelector("#dialogFields").innerHTML = `<div class="quick-actions">
    <button type="button" class="quick-action" data-page="rooms"><span>▦</span><strong>Kelola Unit</strong><small>Tambah atau ubah unit kos</small></button>
    <button type="button" class="quick-action" data-page="tenants"><span>♙</span><strong>Tambah Penghuni</strong><small>Buat sewa dan tagihan baru</small></button>
    <button type="button" class="quick-action" data-page="payments"><span>Rp</span><strong>Catat Pembayaran</strong><small>Verifikasi tagihan lunas</small></button>
  </div>`;
  form.dataset.mode = "quick";
  dialog.showModal();
  document.querySelectorAll(".quick-action").forEach(button => button.onclick = () => {
    dialog.close();
    location.hash = button.dataset.page;
  });
}

function statCard(label, unused, color, display) {
  return `<article class="card stat"><div class="stat-label">${label}</div><div class="stat-value ${color}">${display}</div></article>`;
}

function table(headers, rows) {
  if (!rows.length) return `<div class="empty">Belum ada data</div>`;
  return `<div class="table-wrap"><table><thead><tr>${headers.map(h => `<th>${h}</th>`).join("")}</tr></thead>
    <tbody>${rows.map(row => `<tr>${row.map(cell => `<td>${cell}</td>`).join("")}</tr>`).join("")}</tbody></table></div>`;
}

async function renderRooms() {
  app.innerHTML = `<div class="page-head"><div><div class="eyebrow">Data Master</div><h1>Data Unit</h1></div><button class="button primary" id="addRoom">+ Tambah Unit</button></div><div class="empty">Memuat...</div>`;
  const data = await api("/api/rooms");
  app.innerHTML = `<div class="page-head"><div><div class="eyebrow">Data Master</div><h1>Data Unit</h1></div><button class="button primary" id="addRoom">+ Tambah Unit</button></div>
    <section class="panel"><div class="toolbar"><input id="roomSearch" class="input" placeholder="Cari unit"><select id="roomFilter" class="input"><option value="">Semua status</option><option>EMPTY</option><option>OCCUPIED</option></select></div>
    ${table(["Nama Unit","Harga Sewa","Status","Deskripsi","Aksi"], data.data.map(r =>
      [r.name,rupiah(r.monthly_price),badge(r.status),r.description || "-",
       `<button class="button secondary room-edit" data-id="${r.id}" data-name="${r.name}" data-price="${r.monthly_price}" data-description="${r.description || ""}">Edit</button>
        <button class="button danger room-delete" data-id="${r.id}">Hapus</button>`]))}</section>`;
  document.querySelector("#addRoom").onclick = () => openRoomDialog();
  document.querySelectorAll(".room-edit").forEach(button => button.onclick = () => openRoomDialog(button.dataset));
  document.querySelectorAll(".room-delete").forEach(button => button.onclick = async () => {
    if (!confirm("Hapus unit ini?")) return;
    try { await api(`/api/rooms/${button.dataset.id}`, { method: "DELETE" }); toast("Unit berhasil dihapus"); renderRooms(); }
    catch (error) { toast(error.message); }
  });
  filterTable(document.querySelector("#roomSearch"), document.querySelector("#roomFilter"), "rooms");
}

function openRoomDialog(dataset = {}) {
  document.querySelector("#dialogTitle").textContent = dataset.id ? "Edit Unit" : "Tambah Unit";
  document.querySelector("#dialogFields").innerHTML = `<div class="form-grid">
    <label class="field">Nama Unit<input class="input full" name="name" required value="${dataset.name || ""}"></label>
    <label class="field">Harga Sewa<input class="input full" name="monthly_price" type="number" min="0" required value="${dataset.price || ""}"></label>
    <label class="field" style="grid-column:1/-1">Deskripsi<textarea class="input full" name="description" style="height:72px;padding-top:8px">${dataset.description || ""}</textarea></label></div>`;
  form.dataset.mode = "room";
  form.dataset.id = dataset.id || "";
  dialog.showModal();
}

async function renderTenants() {
  app.innerHTML = `<div class="page-head"><div><div class="eyebrow">Data Master</div><h1>Data Penghuni</h1></div><button class="button primary" id="addTenant">+ Tambah Penghuni</button></div><div class="empty">Memuat...</div>`;
  const [tenants, rooms] = await Promise.all([api("/api/tenants"), api("/api/rooms")]);
  app.innerHTML = `<div class="page-head"><div><div class="eyebrow">Data Master</div><h1>Data Penghuni</h1></div><button class="button primary" id="addTenant">+ Tambah Penghuni</button></div>
    <section class="panel"><div class="toolbar"><input id="tenantSearch" class="input" placeholder="Cari penghuni"></div>
    ${table(["Nama","Telepon","Unit","Mulai Sewa","Status","Aksi"], tenants.data.map(t =>
      [t.full_name,t.phone,t.room_name || "-",t.start_date || "-",badge(t.status),
       t.status === "ACTIVE" ? `<button class="button danger tenant-finish" data-id="${t.id}">Selesai Sewa</button>` : "-"]))}</section>`;
  document.querySelector("#addTenant").onclick = () => openTenantDialog(rooms.data);
  document.querySelectorAll(".tenant-finish").forEach(button => button.onclick = async () => {
    if (!confirm("Nonaktifkan penghuni dan kosongkan unit?")) return;
    try { await api(`/api/tenants/${button.dataset.id}`, { method: "DELETE" }); toast("Penghuni dinonaktifkan"); renderTenants(); }
    catch (error) { toast(error.message); }
  });
  filterTable(document.querySelector("#tenantSearch"), null, "tenants");
}

function openTenantDialog(rooms) {
  const available = rooms.filter(r => r.status === "EMPTY");
  document.querySelector("#dialogTitle").textContent = "Tambah Penghuni";
  document.querySelector("#dialogFields").innerHTML = `<div class="form-grid">
    <label class="field">Nama Lengkap<input class="input full" name="full_name" required></label>
    <label class="field">Nomor Telepon<input class="input full" name="phone" required></label>
    <label class="field">Unit<select class="input full" name="room_id" required>${available.map(r => `<option value="${r.id}">${r.name}</option>`).join("")}</select></label>
    <label class="field">Tanggal Mulai<input class="input full" name="start_date" type="date" required></label>
    <label class="field">Durasi<select class="input full" name="duration_months"><option value="1">1 bulan</option><option value="3">3 bulan</option><option value="6">6 bulan</option><option value="12">12 bulan</option></select></label>
    <label class="field">Harga Sewa<input class="input full" name="rent_price" type="number" min="1" required></label></div>`;
  form.dataset.mode = "tenant";
  form.dataset.id = "";
  dialog.showModal();
}

async function renderPayments() {
  app.innerHTML = `<div class="page-head"><div><div class="eyebrow">Operasional</div><h1>Pembayaran</h1></div></div><div class="empty">Memuat tagihan...</div>`;
  const data = await api("/api/invoices");
  app.innerHTML = `<div class="page-head"><div><div class="eyebrow">Operasional</div><h1>Pembayaran</h1></div></div>
    <section class="panel">${table(["Penghuni","Unit","Jatuh Tempo","Jumlah","Status","Aksi"], data.data.map(i =>
      [i.tenant,i.room,i.due_date,rupiah(i.amount),badge(i.status),
       i.status === "PAID" ? "Lunas" : `<button class="button primary pay-invoice" data-id="${i.id}" data-amount="${i.amount}">Catat Bayar</button>`]))}</section>`;
  document.querySelectorAll(".pay-invoice").forEach(button => button.onclick = () => openPaymentDialog(button.dataset));
}

function openPaymentDialog(dataset) {
  document.querySelector("#dialogTitle").textContent = "Catat Pembayaran";
  document.querySelector("#dialogFields").innerHTML = `<div class="form-grid">
    <label class="field">Jumlah Pembayaran<input class="input full" name="amount" type="number" min="1" required value="${dataset.amount}"></label>
    <label class="field">Tanggal Pembayaran<input class="input full" name="paid_at" type="date" required></label>
    <label class="field">Metode Pembayaran<select class="input full" name="method"><option>CASH</option><option>TRANSFER</option></select></label></div>`;
  form.dataset.mode = "payment";
  form.dataset.id = dataset.id;
  dialog.showModal();
}

async function renderHistory() {
  app.innerHTML = `<div class="page-head"><div><div class="eyebrow">Operasional</div><h1>Riwayat Pembayaran</h1></div></div><div class="empty">Memuat...</div>`;
  const data = await api("/api/payments");
  app.innerHTML = `<div class="page-head"><div><div class="eyebrow">Operasional</div><h1>Riwayat Pembayaran</h1></div></div>
    <section class="panel"><div class="toolbar"><input id="historySearch" class="input" placeholder="Cari penghuni atau unit"><input id="historyDate" class="input" type="date"></div>
    ${table(["Penghuni","Unit","Periode","Jumlah","Tanggal","Metode","Status"], data.data.map(p =>
      [p.tenant,p.room,`${p.period_start} s/d ${p.period_end}`,rupiah(p.amount),p.paid_at,p.method,badge(p.status)]))}</section>`;
  filterTable(document.querySelector("#historySearch"), document.querySelector("#historyDate"), "history");
}

async function renderReports() {
  app.innerHTML = `<div class="page-head"><div><div class="eyebrow">Keuangan</div><h1>Laporan</h1></div></div><div class="empty">Memuat laporan...</div>`;
  const data = await api("/api/reports");
  app.innerHTML = `<div class="page-head"><div><div class="eyebrow">Keuangan</div><h1>Laporan</h1></div></div>
    <section class="cards">
      ${statCard("Total Pemasukan","", "green",rupiah(data.total_income))}
      ${statCard("Pembayaran Lunas","", "blue",`${data.paid_count} transaksi`)}
      ${statCard("Tagihan Tertunda","", "orange",`${data.pending_count} tagihan`)}
      ${statCard("Tagihan Terlambat","", "red",`${data.overdue_count} tagihan`)}
    </section>
    <section class="panel" style="margin-top:14px"><div class="panel-head"><h3>Rekap Bulanan</h3></div>
      ${table(["Bulan","Pemasukan","Jumlah Transaksi"], data.monthly.map(m =>
        [m.month,rupiah(m.income),m.count]))}</section>`;
}

function filterTable(searchInput, filterInput, kind) {
  if (!searchInput) return;
  const apply = () => {
    const search = searchInput.value.toLowerCase();
    const filter = filterInput ? filterInput.value : "";
    const panel = searchInput.closest(".panel");
    panel.querySelectorAll("tbody tr").forEach(row => {
      const text = row.textContent.toLowerCase();
      let visible = text.includes(search);
      if (kind === "rooms" && filter) visible = visible && text.includes(filter.toLowerCase());
      if (kind === "history" && filter) visible = visible && row.textContent.includes(filter);
      row.style.display = visible ? "" : "none";
    });
  };
  searchInput.addEventListener("input", apply);
  if (filterInput) filterInput.addEventListener("input", apply);
  if (kind === "rooms") {
    document.querySelector("#roomFilter").addEventListener("change", apply);
  }
}

async function renderPage(page) {
  currentPage = page;
  document.querySelectorAll(".nav-link").forEach(link =>
    link.classList.toggle("active", link.dataset.page === page));
  try {
    if (page === "rooms") await renderRooms();
    else if (page === "tenants") await renderTenants();
    else if (page === "payments") await renderPayments();
    else if (page === "history") await renderHistory();
    else if (page === "reports") await renderReports();
    else await renderDashboard();
  } catch (error) {
    const hint = PUBLIC_DEMO
      ? "Data demo hanya tersimpan di browser ini."
      : "Pastikan server C sudah berjalan.";
    app.innerHTML = `<div class="panel"><div class="empty">${error.message}<br>${hint}</div></div>`;
  }
}

form.addEventListener("submit", async event => {
  event.preventDefault();
  const data = Object.fromEntries(new FormData(form));
  try {
    if (form.dataset.mode === "room") {
      data.monthly_price = Number(data.monthly_price);
      if (form.dataset.id) await api(`/api/rooms/${form.dataset.id}`, { method: "PUT", body: JSON.stringify(data) });
      else await api("/api/rooms", { method: "POST", body: JSON.stringify(data) });
      dialog.close(); toast("Unit disimpan"); renderRooms();
    } else if (form.dataset.mode === "tenant") {
      data.room_id = Number(data.room_id);
      data.duration_months = Number(data.duration_months);
      data.rent_price = Number(data.rent_price);
      await api("/api/tenants", { method: "POST", body: JSON.stringify(data) });
      dialog.close(); toast("Penghuni ditambahkan"); renderTenants();
    } else if (form.dataset.mode === "payment") {
      data.invoice_id = Number(form.dataset.id);
      data.amount = Number(data.amount);
      await api("/api/payments", { method: "POST", body: JSON.stringify(data) });
      dialog.close(); toast("Pembayaran dicatat"); renderPayments();
    }
  } catch (error) {
    toast(error.message);
  }
});

document.querySelectorAll(".nav-link").forEach(link => {
  link.onclick = () => {
    location.hash = link.dataset.page;
    document.querySelector(".sidebar").classList.remove("open");
  };
});
document.querySelector("#menuButton").onclick = () =>
  document.querySelector(".sidebar").classList.toggle("open");
document.querySelector("#closeDialog").onclick = () => dialog.close();
document.querySelector("#cancelDialog").onclick = () => dialog.close();
document.querySelector("#notificationButton").onclick = async () => {
  try {
    const data = await api("/api/dashboard");
    document.querySelector("#dialogTitle").textContent = "Pusat Pengingat";
    document.querySelector("#dialogFields").innerHTML = `<div class="notification-panel">
      <div class="notification-summary"><strong>${data.overdue}</strong><span>Tagihan terlambat</span></div>
      <div class="notification-summary"><strong>${data.due_today}</strong><span>Jatuh tempo hari ini</span></div>
      <div class="notification-summary"><strong>${data.due_soon}</strong><span>Segera jatuh tempo</span></div>
      ${invoiceDueList(data.closest_invoices)}
    </div>`;
    form.dataset.mode = "notification";
    dialog.showModal();
  } catch (error) {
    toast(error.message);
  }
};

function enterApplication(page = "dashboard") {
  document.body.classList.add("app-mode");
  document.querySelector("#entryScreen").setAttribute("aria-hidden", "true");
  location.hash = page;
  renderPage(page);
}

window.addEventListener("hashchange", () => {
  const page = location.hash.replace("#", "") || "";
  if (page) enterApplication(page);
});

document.querySelector("#entryLogin").onclick = () => enterApplication("dashboard");
document.querySelector("#entryStart").onclick = () => enterApplication("dashboard");
document.querySelector("#entryExplore").onclick = () => enterApplication("rooms");

document.querySelector("#demoNotice").hidden = !PUBLIC_DEMO;

const initialPage = location.hash.replace("#", "");
if (initialPage) {
  enterApplication(initialPage);
} else {
  document.body.classList.remove("app-mode");
}

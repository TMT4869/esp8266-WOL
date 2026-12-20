"use strict";

const strings = {
  language: ["Language","Ngôn ngữ"],
  signOut: ["Sign out","Đăng xuất"],
  signIn: ["Sign in","Đăng nhập"],
  loginHint: ["Use your device password. On first boot, it appears in Serial Monitor.","Dùng mật khẩu thiết bị. Khi khởi động lần đầu, mật khẩu hiện trong Serial Monitor."],
  devicePassword: ["Device password","Mật khẩu thiết bị"],
  devices: ["Devices","Thiết bị"],
  myDevices: ["My devices","Máy của tôi"],
  settings: ["Settings","Cài đặt"],
  back: ["Back","Quay lại"],
  addDevice: ["Add device","Thêm máy"],
  emptyTitle: ["No devices yet","Chưa có thiết bị"],
  emptyHelp: ["Add a computer using its local IP address and Ethernet MAC address.","Thêm máy tính bằng IP nội bộ và địa chỉ MAC của card mạng Ethernet."],
  wifiTitle: ["Wi-Fi","Wi-Fi"],
  telegramTitle: ["Telegram Bot","Telegram Bot"],
  setupHelp: ["Connect WakeLAN to your home Wi-Fi. Then join that same network to manage your devices.","Kết nối WakeLAN vào Wi-Fi nhà. Sau đó vào cùng mạng Wi-Fi để quản lý thiết bị."],
  hostname: ["Hostname","Tên thiết bị trên mạng"],
  saveHostname: ["Save hostname","Lưu tên mạng"],
  ssid: ["Wi-Fi network name","Tên mạng Wi-Fi"],
  wifiPassword: ["Home Wi-Fi password","Mật khẩu Wi-Fi nhà"],
  wifiHelp: ["Use a 2.4 GHz network. Leave the password blank for an open network.","Dùng mạng 2,4 GHz. Để trống mật khẩu nếu mạng không có mật khẩu."],
  connectWifi: ["Connect to Wi-Fi","Kết nối Wi-Fi"],
  telegramHelp: ["Use a private bot to wake devices while away from home.","Dùng bot riêng để bật máy khi đi ra ngoài."],
  botToken: ["Bot token","Token của bot"],
  userId: ["Allowed user ID","ID người dùng được phép"],
  botLanguage: ["Bot language","Ngôn ngữ bot"],
  saveTelegram: ["Save Telegram","Lưu Telegram"],
  disable: ["Disable","Tắt"],
  security: ["Security","Bảo mật"],
  securityHelp: ["The same device password signs you in and connects to ESP-WOL-Setup.","Dùng cùng mật khẩu thiết bị để đăng nhập và kết nối ESP-WOL-Setup."],
  newPassword: ["New device password","Mật khẩu thiết bị mới"],
  confirmPassword: ["Confirm password","Xác nhận mật khẩu"],
  changePassword: ["Change password","Đổi mật khẩu"],
  passwordHelp: ["Use 12–63 printable ASCII characters. Saving restarts the device.","Dùng 12–63 ký tự ASCII, gồm chữ không dấu, số hoặc ký hiệu. Thiết bị sẽ khởi động lại khi lưu."],
  localAccess: ["Local network access","Truy cập mạng nội bộ"],
  close: ["Close","Đóng"],
  deviceName: ["Device name","Tên máy"],
  deviceIp: ["Local IP address","Địa chỉ IP nội bộ"],
  deviceMac: ["Ethernet MAC address","Địa chỉ MAC Ethernet"],
  deviceIcon: ["Device icon","Biểu tượng máy"],
  desktop: ["Desktop","Máy bàn"],
  server: ["Server","Máy chủ"],
  laptop: ["Laptop","Máy tính xách tay"],
  saveDevice: ["Save device","Lưu thiết bị"],
  remove: ["Remove","Xóa"],
  check: ["Check","Kiểm tra"],
  wake: ["Wake","Bật máy"],
  edit: ["Edit","Sửa"],
  editDevice: ["Edit device","Sửa thiết bị"],
  unknown: ["Not checked","Chưa kiểm tra"],
  waiting: ["Waiting for ping","Đang chờ ping"],
  online: ["Online","Trực tuyến"],
  no_reply: ["No reply","Chưa phản hồi"],
  configured: ["Configured","Đã cấu hình"],
  notConfigured: ["Not configured","Chưa cấu hình"],
  certUnavailable: ["Certificates unavailable","Thiếu chứng chỉ"],
  notConnected: ["Wi-Fi not connected","Chưa kết nối Wi-Fi"],
  checking: ["Testing the Wi-Fi connection…","Đang thử kết nối Wi-Fi…"],
  wifiSaved: ["Wi-Fi saved. Join your home network and open the address shown above.","Đã lưu Wi-Fi. Kết nối vào Wi-Fi nhà rồi mở địa chỉ ở trên."],
  wifiFailed: ["Could not join Wi-Fi. Check the network and password. Previous settings are kept.","Không kết nối được Wi-Fi. Kiểm tra tên mạng và mật khẩu. Cấu hình cũ vẫn được giữ."],
  wifiLost: ["If you switched Wi-Fi, join the new network and open the device there. Check the router or Serial Monitor for its IP.","Nếu vừa đổi Wi-Fi, hãy kết nối mạng mới rồi mở WakeLAN. Xem IP trong router hoặc Serial Monitor."],
  wakeSent: ["Wake packet sent.","Đã gửi gói đánh thức."],
  pingStarted: ["Ping check requested.","Đã yêu cầu kiểm tra ping."],
  deviceSaved: ["Device saved.","Đã lưu thiết bị."],
  deviceRemoved: ["Device removed.","Đã xóa thiết bị."],
  removePrompt: ["Remove this device?","Xóa thiết bị này?"],
  disablePrompt: ["Disable the Telegram bot?","Tắt bot Telegram?"],
  telegramSaved: ["Telegram settings saved.","Đã lưu cài đặt Telegram."],
  telegramDisabled: ["Telegram disabled.","Đã tắt Telegram."],
  hostSaved: ["Hostname saved. Use the new address or the local IP.","Đã lưu tên mạng. Dùng địa chỉ mới hoặc IP nội bộ."],
  passwordSaved: ["Device restarting. Sign in with the new password when it returns.","Thiết bị đang khởi động lại. Dùng mật khẩu mới để đăng nhập sau khi thiết bị sẵn sàng."],
  setupPasswordSaved: ["Device restarting. Forget ESP-WOL-Setup on your phone or computer, then reconnect using the new password.","Thiết bị đang khởi động lại. Hãy quên mạng ESP-WOL-Setup trên điện thoại hoặc máy tính rồi kết nối lại bằng mật khẩu mới."],
  badMatch: ["Passwords do not match.","Mật khẩu xác nhận chưa khớp."],
  auth: ["Incorrect device password.","Sai mật khẩu thiết bị."],
  expired: ["Session ended. Please sign in again.","Phiên đã kết thúc. Vui lòng đăng nhập lại."],
  retry_later: ["Too many attempts. Wait 30 seconds and try again.","Quá nhiều lần thử. Chờ 30 giây rồi thử lại."],
  networkError: ["Could not reach WakeLAN. Check your Wi-Fi connection and try again.","Không truy cập được WakeLAN. Kiểm tra kết nối Wi-Fi rồi thử lại."],
  actionError: ["The request failed. Check the device state before trying again.","Yêu cầu thất bại. Kiểm tra trạng thái thiết bị trước khi thử lại."],
  device_fields: ["Check the name, IPv4 address and Ethernet MAC address.","Kiểm tra tên, địa chỉ IPv4 và MAC Ethernet."],
  duplicate: ["That IP address or MAC address is already in use.","IP hoặc MAC này đã được dùng."],
  busy: ["Wait for the current check to finish.","Chờ lượt kiểm tra hiện tại kết thúc."],
  busy_or_unavailable: ["Device is busy or unreachable on the current Wi-Fi subnet.","Thiết bị đang bận hoặc nằm ngoài mạng con Wi-Fi hiện tại."],
  device: ["This device is no longer in the list.","Thiết bị này đã không còn trong danh sách."],
  limit: ["WakeLAN supports up to 10 devices.","WakeLAN hỗ trợ tối đa 10 thiết bị."],
  wifi_fields: ["Check the Wi-Fi name and password lengths.","Kiểm tra độ dài tên và mật khẩu Wi-Fi."],
  wifi_trial: ["Wait for the Wi-Fi test to finish.","Chờ kiểm tra Wi-Fi hoàn tất."],
  telegram_fields: ["Check the bot token and numeric user ID.","Kiểm tra token của bot và ID dạng số."],
  password_length: ["Use 12–63 characters for the device password.","Dùng 12–63 ký tự cho mật khẩu thiết bị."],
  password_ascii: ["Use printable ASCII characters for the device password.","Dùng ký tự ASCII in được cho mật khẩu thiết bị."],
  storage: ["Could not save to the device.","Không lưu được vào bộ nhớ thiết bị."],
  memory: ["WakeLAN is low on memory. Try again in a moment.","WakeLAN đang thiếu bộ nhớ. Hãy đợi một lúc rồi thử lại."]
};
const byId = id => document.getElementById(id);
const deviceIcons = [
  "M3 4h18v13H3zM12 17v4m-4 0h8",
  "M3 3h18v7H3zM3 14h18v7H3zM6 6.5h1m-1 11h1",
  "M4 5h16v12H4zM2 20h20"
];
let language = "en";
try {
  if (localStorage.getItem("wakelan-language") === "vi") language = "vi";
} catch { /* Private browsing can restrict storage. */ }

let session = "";
let state;
let page = "devices";
let settingsDetail;
let editingId;
let listKey;
let notice;
let formBusy = false;
let pollTask;
let wifiPending = false;

function t(key) {
  return (Object.hasOwn(strings, key) ? strings[key] : strings.actionError)[language === "vi" ? 1 : 0];
}

function translate(root = document) {
  for (const element of root.querySelectorAll("[data-t]")) {
    element.textContent = t(element.dataset.t);
  }
}

function showNotice(key, error = false) {
  notice = key ? { key, error } : null;
  const element = byId("notice");
  element.hidden = !notice;
  element.classList.toggle("error", error);
  element.textContent = key ? t(key) : "";
}

function renderPage() {
  byId("login").hidden = Boolean(session);
  byId("navigation").hidden = !session;
  byId("logout").hidden = !session;
  for (const section of ["devices", "settings"]) {
    byId(section).hidden = !session || section !== page;
  }
  for (const button of document.querySelectorAll("[data-page]")) {
    if (button.dataset.page === page) button.setAttribute("aria-current", "page");
    else button.removeAttribute("aria-current");
  }
  byId("settings-overview").hidden = Boolean(settingsDetail);
  byId("settings").setAttribute("aria-labelledby", settingsDetail ? "settings-" + settingsDetail + "-title" : "settings-title");
  for (const section of document.querySelectorAll(".settings-detail")) {
    section.hidden = section.id !== "settings-" + settingsDetail;
  }
}

function openPage(section, detail) {
  page = section;
  settingsDetail = detail;
  renderPage();
}

function lock(key) {
  session = "";
  state = undefined;
  wifiPending = false;
  settingsDetail = undefined;
  listKey = undefined;
  byId("device-list").replaceChildren();
  byId("network-label").textContent = "NodeMCU ESP8266";
  if (byId("device-dialog").open) byId("device-dialog").close();
  for (const form of document.forms) form.reset();
  renderPage();
  showNotice(key, key === "expired");
}

async function api(route, body) {
  const headers = {};
  if (session) headers.Authorization = "Bearer " + session;
  if (body !== undefined) headers["Content-Type"] = "application/json";
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 12000);
  let response;
  let result;
  try {
    response = await fetch("/api/" + route, {
      method: body === undefined ? "GET" : "POST",
      body: body === undefined ? undefined : JSON.stringify(body),
      headers, signal: controller.signal, cache: "no-store"
    });
    result = await response.json();
  } catch {
    throw new Error("networkError");
  } finally {
    clearTimeout(timeout);
  }
  if (response.status === 401 && route !== "login") {
    lock("expired");
    throw new Error("expired");
  }
  if (!response.ok) throw new Error(result.result || "actionError");
  return result;
}

function renderDevices() {
  const devices = state.devices;
  byId("empty").hidden = devices.length > 0;
  byId("add-device").disabled = devices.length >= 10;
  const key = JSON.stringify([language, state.connected, devices]);
  if (key === listKey) return;
  listKey = key;
  const list = byId("device-list");
  const focus = list.contains(document.activeElement) ? document.activeElement : null;
  const rows = document.createDocumentFragment();
  let focusReplacement;
  for (const device of devices) {
    const row = byId("device-template").content.cloneNode(true);
    row.querySelector("h3").textContent = device.name;
    row.querySelector(".device-ip").textContent = device.ip;
    row.querySelector(".device-icon path").setAttribute("d", deviceIcons[device.icon] || deviceIcons[0]);
    const status = row.querySelector(".state");
    status.dataset.state = device.status;
    status.textContent = t(device.status);
    translate(row);
    for (const button of row.querySelectorAll("button")) {
      button.dataset.id = device.id;
      button.setAttribute("aria-label", t(button.dataset.action) + " · " + device.name);
      button.disabled = device.status === "waiting" ||
        (button.dataset.action !== "edit" && !state.connected);
      if (focus?.dataset.id === button.dataset.id && focus.dataset.action === button.dataset.action) {
        focusReplacement = button;
      }
    }
    rows.append(row);
  }
  list.replaceChildren(rows);
  if (focusReplacement && !focusReplacement.disabled) focusReplacement.focus({ preventScroll: true });
}

function renderNetwork() {
  const localUrl = byId("local-url");
  const localIp = byId("local-ip");
  const host = state.hostname + ".local";
  if (state.mdns) localUrl.href = "http://" + host + "/";
  else localUrl.removeAttribute("href");
  localUrl.textContent = host;
  localIp.hidden = !state.connected;
  if (state.connected) {
    localIp.href = "http://" + state.ip + "/";
    localIp.textContent = state.ip;
  }
  byId("setup-hint").hidden = Boolean(state.ssid);
  byId("wifi-summary").textContent = state.connected ? state.ssid : t("notConnected");
  byId("network-label").textContent = state.connected ?
    state.ssid + " · " + state.ip : t("notConnected");
  const progress = byId("wifi-progress");
  const key = state.wifi === "checking" ? "checking" :
    state.wifi === "saved" ? "wifiSaved" : state.wifi === "failed" ? "wifiFailed" : "";
  progress.textContent = key ? t(key) : "";
  progress.hidden = !key;
  byId("wifi-form").querySelector("button").disabled = state.wifi === "checking";
  const botStatus = byId("telegram-status");
  botStatus.textContent = t(!state.certReady ? "certUnavailable" :
    state.telegramConfigured ? "configured" : "notConfigured");
  botStatus.dataset.state = state.certReady && state.telegramConfigured ? "online" : "unknown";
  byId("disable-telegram").disabled = !state.telegramConfigured;
}

function updateForms() {
  byId("hostname-form").elements.hostname.value = state.hostname || "wakelan";
  byId("wifi-form").elements.ssid.value = state.ssid;
  byId("telegram-form").elements.userId.value = state.userId;
  byId("telegram-form").elements.language.value = state.language;
}

async function refresh() {
  state = await api("state");
  if (wifiPending && state.wifi !== "checking") wifiPending = false;
  renderDevices();
  renderNetwork();
  if (notice?.key === "networkError" || notice?.key === "wifiLost") showNotice(null);
}

function showDeviceError(key) {
  const element = byId("device-error");
  element.hidden = !key;
  element.dataset.key = key || "";
  element.textContent = key ? t(key) : "";
}

async function run(action, options = {}) {
  if (formBusy) return;
  formBusy = true;
  const { button, dialog } = options;
  if (button) button.disabled = true;
  try {
    await pollTask;
    if (dialog) showDeviceError(null);
    else showNotice(null);
    await action();
  } catch (error) {
    const key = error.message;
    if (key !== "expired") {
      if (dialog && byId("device-dialog").open) showDeviceError(key);
      else showNotice(key, true);
    }
  } finally {
    if (button?.isConnected) button.disabled = false;
    formBusy = false;
    if (state) renderNetwork();
  }
}

function submit(id, action, dialog = false) {
  byId(id).addEventListener("submit", event => {
    event.preventDefault();
    const form = event.currentTarget;
    const data = Object.fromEntries(new FormData(form));
    run(() => action(data, form), { button: event.submitter, dialog });
  });
}

submit("login-form", async (data, form) => {
  const result = await api("login", data);
  session = result.session;
  form.reset();
  try {
    await refresh();
  } catch (error) {
    lock();
    throw new Error(error.message === "expired" ? "auth" : error.message);
  }
  updateForms();
  if (state.ssid) openPage("devices");
  else openPage("settings", "wifi");
});

byId("logout").onclick = () => run(async () => {
  try { await api("logout", {}); }
  finally { lock(); }
});
for (const button of document.querySelectorAll("[data-page]")) {
  button.onclick = () => openPage(button.dataset.page);
}
for (const button of document.querySelectorAll("[data-settings-open]")) {
  button.onclick = () => {
    openPage("settings", button.dataset.settingsOpen);
    byId("settings-" + settingsDetail + "-title").focus();
  };
}
for (const button of document.querySelectorAll("[data-settings-back]")) {
  button.onclick = () => {
    const detail = settingsDetail;
    openPage("settings");
    document.querySelector('[data-settings-open="' + detail + '"]').focus();
  };
}

function openDevice(device) {
  if (formBusy) return;
  editingId = device?.id;
  const form = byId("device-form");
  form.elements.name.value = device?.name || "";
  form.elements.ip.value = device?.ip || "";
  form.elements.mac.value = device?.mac || "";
  form.elements.icon.value = String(device?.icon ?? 0);
  byId("device-dialog-title").textContent = t(editingId ? "editDevice" : "addDevice");
  byId("remove-device").hidden = editingId === undefined;
  showDeviceError(null);
  byId("device-dialog").showModal();
}

byId("add-device").onclick = () => openDevice();
byId("close-dialog").onclick = () => byId("device-dialog").close();
byId("device-dialog").addEventListener("close", () => byId("device-form").reset());

byId("device-list").onclick = event => {
  const button = event.target.closest("button[data-action]");
  if (!button || button.disabled || !state) return;
  const id = Number(button.dataset.id);
  const device = state.devices.find(item => item.id === id);
  if (!device) return;
  const action = button.dataset.action;
  if (action === "edit") return openDevice(device);
  run(async () => {
    await api(action, { id });
    const current = state.devices.find(item => item.id === id);
    if (current) current.status = "waiting";
    renderDevices();
    showNotice(action === "wake" ? "wakeSent" : "pingStarted");
  }, { button });
};

submit("device-form", async data => {
  if (editingId !== undefined) data.id = editingId;
  data.icon = Number(data.icon);
  const { id } = await api("device", data);
  const device = { id, name: data.name.trim(), ip: data.ip, mac: data.mac.toUpperCase(), icon: data.icon, status: "unknown" };
  const index = state.devices.findIndex(item => item.id === id);
  if (index === -1) state.devices.push(device);
  else state.devices[index] = device;
  renderDevices();
  byId("device-dialog").close();
  showNotice("deviceSaved");
}, true);
byId("remove-device").onclick = event => {
  if (!confirm(t("removePrompt"))) return;
  run(async () => {
    await api("delete", { id: editingId });
    state.devices = state.devices.filter(device => device.id !== editingId);
    renderDevices();
    byId("device-dialog").close();
    showNotice("deviceRemoved");
  }, { button: event.currentTarget, dialog: true });
};

submit("hostname-form", async data => {
  await api("hostname", data);
  state.hostname = data.hostname.toLowerCase();
  state.mdns = false;
  byId("hostname-form").elements.hostname.value = state.hostname;
  showNotice("hostSaved");
});
submit("wifi-form", async (data, form) => {
  await api("wifi", data);
  form.elements.password.value = "";
  wifiPending = true;
  state.wifi = "checking";
});
submit("telegram-form", async (data, form) => {
  await api("telegram", data);
  form.elements.token.value = "";
  state.telegramConfigured = true;
  state.userId = data.userId;
  state.language = data.language;
  showNotice("telegramSaved");
});
byId("disable-telegram").onclick = event => {
  if (!confirm(t("disablePrompt"))) return;
  run(async () => {
    const form = byId("telegram-form");
    await api("telegram", { token: "", userId: "", language: form.elements.language.value });
    form.elements.token.value = "";
    form.elements.userId.value = "";
    state.telegramConfigured = false;
    showNotice("telegramDisabled");
  }, { button: event.currentTarget });
};
submit("password-form", async data => {
  if (data.password !== data.confirmation) throw new Error("badMatch");
  if (!/^[ -~]+$/.test(data.password)) throw new Error("password_ascii");
  await api("password", { password: data.password });
  lock(state.setup && location.hostname === "192.168.4.1" ? "setupPasswordSaved" : "passwordSaved");
});

function renderLanguage() {
  document.documentElement.lang = language;
  byId("language").value = language;
  byId("language-order").textContent = language === "vi" ? "VI / EN" : "EN / VI";
  translate();
  for (const button of document.querySelectorAll("[data-settings-open]")) {
    const heading = button.closest(".settings-row").querySelector("h3");
    button.setAttribute("aria-label", t("edit") + " · " + heading.textContent);
  }
  if (notice) showNotice(notice.key, notice.error);
  if (byId("device-dialog").open) {
    byId("device-dialog-title").textContent = t(editingId ? "editDevice" : "addDevice");
    showDeviceError(byId("device-error").dataset.key);
  }
  if (state) {
    renderDevices();
    renderNetwork();
  }
}
byId("language").onchange = event => {
  language = event.target.value;
  try { localStorage.setItem("wakelan-language", language); } catch { /* Works for this page. */ }
  renderLanguage();
};

async function poll() {
  if (session && !formBusy && !document.hidden) {
    pollTask = refresh().catch(error => {
      if (error.message !== "expired") showNotice(wifiPending ? "wifiLost" : "networkError", true);
    });
    await pollTask;
    pollTask = undefined;
  }
  const waiting = state?.devices.some(device => device.status === "waiting");
  setTimeout(poll, waiting || wifiPending ? 2500 : 5000);
}

renderLanguage();
renderPage();
poll();


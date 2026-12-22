// Reconstructed single-shift attendance endpoint. All times use IST.
const TZ = "Asia/Kolkata";
const format = (date, pattern) => Utilities.formatDate(date, TZ, pattern);
const dayOf = date => format(date, "yyyy-MM-dd");
const deadline = day => new Date(day + "T22:00:00+05:30");

function decide(now, start, finish) {
  if (now >= deadline(dayOf(now))) return "CLOSED";
  if (!start) return "IN";
  if (finish) return "DONE";
  return now - start < 60000 ? "DUPLICATE" : "OUT";
}

function locked(work) {
  const lock = LockService.getScriptLock();
  lock.waitLock(10000);
  try {
    const id = PropertiesService.getScriptProperties().getProperty("SHEET_ID");
    const sheet = SpreadsheetApp.openById(id).getSheetByName("Attendance");
    if (!sheet || !sheet.getLastRow()) throw Error("Missing sheet or headers");
    const result = work(sheet, sheet.getDataRange().getValues());
    SpreadsheetApp.flush();
    return result;
  } finally {
    lock.releaseLock();
  }
}

function finishRow(sheet, index, start, end, label) {
  sheet.getRange(index + 1, 5, 1, 3).setValues([[end, label, (end - start) / 3600000]]);
}

function doPost(e) {
  const reply = value => ContentService.createTextOutput(value);
  const p = e.parameter;
  const props = PropertiesService.getScriptProperties();
  const expected = props.getProperty("DEVICE_TOKEN");
  if (!expected || !/^[a-f0-9]{64}$/i.test(expected) || p.token !== expected ||
      !/^[1-9][0-9]{0,2}$/.test(p.id) || Number(p.id) > 127) return reply("DENIED");
  const alias = props.getProperty("SLOT_" + p.id);
  if (!alias || !/^[a-zA-Z0-9 _-]{1,40}$/.test(alias)) return reply("DENIED");
  return reply(locked((sheet, rows) => {
    const now = new Date();
    const day = dayOf(now);
    const i = rows.findIndex((r, n) => n > 0 && String(r[1]) === p.id &&
      r[3] instanceof Date && dayOf(r[3]) === day);
    const row = rows[i] || [];
    const action = decide(now, row[3], row[4]);
    if (action === "IN")
      sheet.appendRow([day, Number(p.id), alias, now, "", action, "", day.slice(0, 7)]);
    if (action === "OUT") finishRow(sheet, i, row[3], now, action);
    return action;
  }));
}

function closeOpenShifts() {
  locked((sheet, rows) => {
    const now = new Date();
    rows.forEach((r, i) => {
      if (!i || !(r[3] instanceof Date) || r[4]) return;
      const end = deadline(dayOf(r[3]));
      if (now >= end && end >= r[3]) finishRow(sheet, i, r[3], end, "AUTO_OUT");
    });
  });
}

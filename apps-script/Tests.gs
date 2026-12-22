function testRules() {
  const at = t => new Date("2026-02-09T" + t + "+05:30");
  const start = at("09:00:00");
  const end = at("17:00:00");
  const cases = [
    [start, null, null, "IN"],
    [at("09:00:59"), start, null, "DUPLICATE"],
    [at("09:01:00"), start, null, "OUT"],
    [end, start, null, "OUT"],
    [at("18:00:00"), start, end, "DONE"],
    [at("22:00:00"), start, null, "CLOSED"],
    [at("23:00:00"), null, null, "CLOSED"]
  ];
  for (const [now, a, b, expected] of cases) {
    if (decide(now, a, b) !== expected) throw Error(expected);
  }
  return cases.length;
}

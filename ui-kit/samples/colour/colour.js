/* Trial of colour styles. Has its own storage key and changes no progress. */
(function () {
  const HUES = [265, 200, 310, 65, 235, 345, 170, 285, 90, 215, 325, 145, 250, 50, 185, 300, 125, 225, 335, 75];
  const KEY = "c-book-colour-trial", root = document.documentElement;
  let now = { style: "both", warm: false };
  try { now = JSON.parse(localStorage.getItem(KEY)) || now; } catch (e) { /* only for this page */ }
  const hue = (part) => HUES[(part - 1 + HUES.length) % HUES.length];
  function apply() {
    root.dataset.colour = now.style;
    root.toggleAttribute("data-warm", now.warm);
    try { localStorage.setItem(KEY, JSON.stringify(now)); } catch (e) { /* only for this page */ }
  }
  apply();
  root.style.setProperty("--h", 265);
  document.addEventListener("DOMContentLoaded", function () {
    const id = document.body.dataset.id, title = document.querySelector("main > h1");
    if (id && title) {
      root.style.setProperty("--h", hue(parseInt(id, 10)));
      const box = document.createElement("div"), huge = document.createElement("span"), small = document.querySelector("main > .chapter-id");
      box.className = "opening"; huge.className = "huge"; huge.setAttribute("aria-hidden", "true");
      huge.textContent = String(parseInt(id, 10));
      title.before(box); if (small) box.append(small); box.append(title, huge);
    }
    document.querySelectorAll("#side details, .part").forEach(function (part) {
      const n = parseInt((part.querySelector("summary small, summary .num") || {}).textContent, 10);
      if (n) { part.dataset.hue = n; part.style.setProperty("--ph", hue(n)); }
    });
    const bar = document.createElement("div"); bar.id = "try";
    const buttons = [["now", "As now"], ["parts", "Part colours"], ["boxes", "Coloured boxes"], ["both", "Both"], ["warm", "+ Warm paper"]].map(function ([key, label]) {
      const b = document.createElement("button"); b.type = "button"; b.textContent = label;
      b.onclick = function () { if (key === "warm") now.warm = !now.warm; else now.style = key; apply(); show(); };
      bar.append(b); return [key, b];
    });
    const show = () => buttons.forEach(([key, b]) => b.setAttribute("aria-pressed", String(key === "warm" ? now.warm : now.style === key)));
    show(); document.body.append(bar);
  });
})();

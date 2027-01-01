/* The C Book: one script for every page. Without it, all text and tables still show.
   It never runs C. Every output on the page was recorded earlier from a real run. */
(function () {
  "use strict";

  // ---- Saved progress. If the browser refuses, the site works and says so.
  const KEY = "c-book";
  let saved = { read: {}, tasks: {} };
  let canSave = true;
  try {
    const old = JSON.parse(localStorage.getItem(KEY));
    if (old && old.read && old.tasks) saved = old;
    localStorage.setItem(KEY, JSON.stringify(saved));
  } catch (e) {
    canSave = false;
  }
  function save() {
    try { localStorage.setItem(KEY, JSON.stringify(saved)); } catch (e) { canSave = false; }
  }

  // The place where the reader stopped. It has a key of its own: this page writes it often, and
  // must not overwrite ticks that were made in another tab in the meantime.
  const LAST = "c-book-last";
  function lastPlace() {
    try { return JSON.parse(localStorage.getItem(LAST)) || null; } catch (e) { return null; }
  }

  // Set the theme before the page is drawn.
  const root = document.documentElement;
  const wantsDark = window.matchMedia && matchMedia("(prefers-color-scheme: dark)").matches;
  root.dataset.theme = saved.theme || (wantsDark ? "dark" : "light");
  root.toggleAttribute("data-warm", !!saved.warm && saved.theme === "light");
  root.classList.toggle("core-only", !!saved.core);

  const all = (sel, from) => Array.from((from || document).querySelectorAll(sel));
  const one = (sel, from) => (from || document).querySelector(sel);
  function make(tag, props, ...kids) {
    const el = Object.assign(document.createElement(tag), props || {});
    el.append(...kids);
    return el;
  }
  function verdict(box, good, text) {
    const el = one(".verdict", box);
    el.className = "verdict " + (good ? "good" : "bad");
    el.textContent = (good ? "✓ " : "✗ ") + text;
  }

  document.addEventListener("DOMContentLoaded", function () {
    topBar();
    contents();
    routes();
    followRoute();
    onThisPage();
    taskList();
    ticks();
    progress();
    copyButtons();
    search();
    rememberPlace();
    start();
    all(".quiz").forEach(quiz);
    all(".predict").forEach(predict);
    all(".steps").forEach(steps);
    all(".memory").forEach(memory);
    all(".find-bug").forEach(findBug);
    all(".reorder").forEach(reorder);
    all(".bits").forEach(bits);
    all(".box").forEach(hints);
  });

  // ---- Page frame
  function topBar() {
    const theme = one("#theme"), core = one("#core"), menu = one("#menu"), side = one("#side");
    themes(theme);
    core.setAttribute("aria-pressed", String(!!saved.core));
    core.onclick = function () {
      saved.core = !saved.core;
      root.classList.toggle("core-only", saved.core);
      core.setAttribute("aria-pressed", String(saved.core));
      save();
    };
    if (!menu) return;
    const open = function (yes) {
      side.classList.toggle("open", yes);
      menu.setAttribute("aria-expanded", String(yes));
    };
    menu.onclick = () => open(!side.classList.contains("open"));
    document.addEventListener("keydown", function (e) {
      if (e.key === "Escape" && side.classList.contains("open")) { open(false); menu.focus(); }
    });
    one("main").addEventListener("click", () => open(false));
  }

  // Three themes. Warm is the light one with other greys.
  function themes(button) {
    const list = make("div", { className: "themes", hidden: true });
    const choices = [["White", "light", false, "#ffffff"], ["Warm", "light", true, "#f5ead2"],
      ["Dark", "dark", false, "#111215"]].map(function ([name, theme, warm, colour]) {
      const dot = make("i"), choice = make("button", { type: "button" }, dot, name);
      dot.style.background = colour;
      choice.onclick = function () {
        saved.theme = root.dataset.theme = theme;
        saved.warm = warm;
        root.toggleAttribute("data-warm", warm);
        save(); mark();
      };
      list.append(choice);
      return [choice, theme, warm];
    });
    const mark = () => choices.forEach(([choice, theme, warm]) => choice.setAttribute("aria-pressed",
      String(root.dataset.theme === theme && root.hasAttribute("data-warm") === warm)));
    const open = function (yes) {
      list.hidden = !yes;
      button.setAttribute("aria-expanded", String(yes));
    };
    button.title = "Theme";
    button.onclick = () => open(list.hidden);
    button.after(list);
    document.addEventListener("click", (e) => { if (!list.contains(e.target) && !button.contains(e.target)) open(false); });
    document.addEventListener("keydown", (e) => { if (e.key === "Escape" && !list.hidden) { open(false); button.focus(); } });
    mark();
  }

  function contents() {
    const side = one("#side"), here = document.body.dataset.slug;
    if (side && window.BOOK) {
      window.BOOK.parts.forEach(function (part) {
        const list = make("ol");
        part.chapters.forEach(function ([slug, title, written, number]) {
          const li = make("li", { className: written ? "" : "soon" },
            make("span", { className: "num", textContent: number }));
          li.dataset.slug = slug;
          li.append(written ? make("a", { href: slug + ".html", textContent: title })
            : make("span", { textContent: title, title: "Not written yet" }));
          if (slug === here) {
            li.className = "here";
            li.lastChild.setAttribute("aria-current", "page");
          }
          list.append(li);
        });
        side.append(make("details", { open: part.chapters.some((c) => c[0] === here) },
          partSummary(part), list));
      });
    }
    markRead();
  }

  // "Part 6: Pointers" becomes a number and a name.
  function partSummary(part) {
    const [, number, name] = /^(?:Part (\d+): )?(.*)$/.exec(part.title);
    const badge = make("small", { className: "hue", textContent: number || "" });
    badge.style.setProperty("--ph", part.hue);
    return make("summary", {}, badge, make("span", { textContent: name }));
  }

  function markRead() {
    all("li[data-slug]").forEach((li) => li.classList.toggle("read", !!saved.read[li.dataset.slug]));
  }

  // ---- Routes: the reader follows all chapters, or only those of one way through the book
  const chapters = () => (window.BOOK ? window.BOOK.parts : []).flatMap((p) => p.chapters).filter((c) => c[2]);
  function routeSlugs() {
    const list = window.BOOK && window.BOOK.routes && window.BOOK.routes[saved.route];
    return list || chapters().map((c) => c[0]);
  }

  // The cards on the cover.
  function routes() {
    const cards = all("[data-route]").map(function (card) {
      const name = card.dataset.route, button = make("button", { type: "button", className: "choice" });
      button.onclick = function () {
        saved.route = name;
        if (name !== "firmware") saved.core = name === "first";
        root.classList.toggle("core-only", !!saved.core);
        one("#core").setAttribute("aria-pressed", String(!!saved.core));
        save(); mark(); followRoute(); progress(); start();
      };
      card.append(button);
      return [card, button, name];
    });
    const mark = () => cards.forEach(function ([card, button, name]) {
      const mine = (saved.route || "") === name;
      card.classList.toggle("mine", mine);
      button.setAttribute("aria-pressed", String(mine));
      button.textContent = mine ? "✓ You read it this way" : "Read it this way";
    });
    mark();
  }

  // Chapters that are not on the route stay there, but step back. "Next" leads along the route.
  function followRoute() {
    const on = new Set(routeSlugs()), here = document.body.dataset.slug, around = one(".around");
    all("li[data-slug]").forEach((li) => li.classList.toggle("off", !on.has(li.dataset.slug)
      && !li.dataset.slug.startsWith("90-")));               // the appendices belong to every route
    if (!around || !saved.route || !on.has(here)) return;
    const order = chapters(), at = order.findIndex((c) => c[0] === here);
    const before = order.slice(0, at).filter((c) => on.has(c[0])).pop();
    const after = order.slice(at + 1).find((c) => on.has(c[0]));
    const link = (kind, label, c) => make("a", { className: kind, href: c[0] + ".html" },
      make("small", { textContent: label }), c[1]);
    if (!before && !after) return;
    around.replaceChildren(...(before ? [link("previous", "Previous", before)] : []),
      ...(after ? [link("next", "Next", after)] : [make("a", { className: "next", href: "index.html" },
        make("small", { textContent: "This was the end of your route" }), "Choose how to go on")]));
  }

  // ---- Continue where you stopped
  // Saves the last element that has passed the top of the window, and how far it has passed.
  function rememberPlace() {
    const here = document.body.dataset.slug, main = one("main");
    if (!here || here.startsWith("90-")) return;            // one only looks things up in an appendix
    const places = all("[id]", main), top = 70;
    if (location.hash === "#resume") {
      const last = lastPlace(), el = last && last.slug === here && document.getElementById(last.id);
      if (el) {
        if (el.closest(".tier")) el.closest(".tier").open = true;
        const go = () => scrollTo({ top: el.getBoundingClientRect().top + scrollY + last.past - top, behavior: "instant" });
        go();
        addEventListener("load", go, { once: true });       // pictures and fonts are there now
      }
      history.replaceState(null, "", location.pathname + location.search);
    }
    let moved = false;
    addEventListener("scroll", () => { moved = true; }, { passive: true });
    const keep = function () {
      if (!moved || scrollY < innerHeight / 2) return;       // only had a short look
      moved = false;
      const el = places.filter((p) => p.getClientRects().length && p.getBoundingClientRect().top <= top).pop();
      if (!el) return;
      const last = { slug: here, id: el.id, past: Math.round(top - el.getBoundingClientRect().top) };
      try { localStorage.setItem(LAST, JSON.stringify(last)); } catch (e) { /* then it is not saved */ }
    };
    setInterval(keep, 2000);
    addEventListener("pagehide", keep);
    document.addEventListener("visibilitychange", keep);
  }

  // The big button on the cover.
  function start() {
    const button = one("#start");
    if (!button) return;
    const show = function () {
      const order = chapters(), on = routeSlugs(), last = lastPlace();
      let slug = last && order.some((c) => c[0] === last.slug) ? last.slug : null, hash = "#resume";
      if (!slug || saved.read[slug]) {                       // finished: go on with the next one
        const done = order.map((c) => c[0]).filter((s) => s === slug || (!slug && saved.read[s])).pop();
        const from = order.findIndex((c) => c[0] === done) + 1;
        const next = order.slice(from).find((c) => on.includes(c[0]) && !saved.read[c[0]]);
        slug = next ? next[0] : null;
        hash = "";
        if (!done) slug = null;
      }
      const chapter = order.find((c) => c[0] === slug);
      button.href = (chapter ? slug : on[0] || order[0][0]) + ".html" + (chapter ? hash : "");
      button.textContent = chapter ? "Continue: " + chapter[1] : "Start reading";
    };
    show();
    addEventListener("pageshow", (e) => { if (e.persisted) show(); });
  }

  // ---- Search. Its data is large, so it is loaded when somebody searches for the first time.
  function search() {
    const button = one("#find");
    if (!button || !window.HTMLDialogElement) { if (button) button.hidden = true; return; }
    const input = make("input", { type: "search", placeholder: "Search the book", autocomplete: "off", spellcheck: false });
    const list = make("ul", { id: "found" }), note = make("p", { className: "note" });
    const box = make("dialog", { className: "search" }, input, note, list);
    input.setAttribute("aria-label", "Search the book");
    note.setAttribute("role", "status");
    box.setAttribute("aria-label", "Search");
    document.body.append(box);
    let state = "";                                          // "", "loading", "ready" or "failed"
    const hint = "For example: realloc, dangling pointer, state machine";

    const load = function () {
      if (state === "loading" || state === "ready") return;
      state = "loading";
      const script = make("script", { src: "search.js" });
      script.onload = function () { state = "ready"; show(); };
      script.onerror = function () { state = "failed"; script.remove(); show(); };
      document.head.append(script);
    };
    const open = function () { load(); box.showModal(); input.select(); show(); };

    // How well does a text fit? Each word of the question must be the beginning of a word in it.
    const begins = (text, word) => text === word || text.startsWith(word) || text.includes(" " + word)
      || text.includes("_" + word) || text.includes("-" + word);
    const fits = (text, words) => words.every((w) => begins(text, w));

    const look = function (question) {
      const words = question.split(/\s+/), found = [], core = root.classList.contains("core-only");
      window.SEARCH.words.forEach(function ([word, meaning, slug]) {
        const low = word.toLowerCase(), plain = low.replace(/ \(.*/, "");
        if (fits(low, words)) found.push([plain === question ? 300 : 90 - low.length, word, meaning, slug, "", true]);
      });
      window.SEARCH.pages.forEach(function ([slug, title, sections]) {
        const low = title.toLowerCase(), id = slug.slice(0, 5), name = id + " " + title;
        if (fits(low, words) || question === id) found.push([low === question ? 250 : 200 - low.length / 10, title, "Chapter " + id, slug, ""]);
        sections.forEach(function ([anchor, heading, folded, terms]) {
          if (folded && core) return;
          const head = heading.toLowerCase();
          let score = fits(head, words) ? 120 - head.length / 10 : 0;
          if (score && begins(head.slice(0, question.length), question)) score += 60;
          terms.split("|").forEach(function (entry) {
            const cut = entry.lastIndexOf("*"), term = entry.slice(0, cut), count = +entry.slice(cut + 1);
            if (term === question || term.replace(/s$/, "") === question) score += 30 + 9 * Math.min(count, 6);
            else if (!score && fits(term, words)) score = 20 + Math.min(count, 12);
          });
          if (score) found.push([score, heading, name, slug, "#" + anchor]);
        });
      });
      return found.sort((a, b) => b[0] - a[0]);
    };

    const show = function () {
      const question = input.value.trim().toLowerCase().replace(/\(\)$/, "");
      list.replaceChildren();
      if (state === "failed") { note.textContent = "The file search.js is missing, so the search does not work."; return; }
      if (state !== "ready") { note.textContent = "Loading ..."; return; }
      if (question.length < 2) { note.textContent = hint; return; }
      const found = look(question);
      note.textContent = found.length ? "" : "Nothing found. Try one word, or the name of a function.";
      found.slice(0, 20).forEach(function ([, head, text, slug, hash, isWord]) {
        const link = make("a", { href: slug + ".html" + hash }, make("b", { textContent: head }),
          make("span", { textContent: text }));
        link.onclick = () => box.close();                    // it may be a place on this page
        list.append(make("li", { className: isWord ? "word" : "" }, link));
      });
    };

    button.onclick = open;
    input.oninput = show;
    box.onclick = (e) => { if (e.target === box) box.close(); };
    box.onkeydown = function (e) {
      const links = all("a", list), at = links.indexOf(document.activeElement);
      if (e.key === "Enter" && at < 0 && links[0]) { e.preventDefault(); links[0].click(); }
      if (e.key !== "ArrowDown" && e.key !== "ArrowUp") return;
      e.preventDefault();
      const next = at + (e.key === "ArrowDown" ? 1 : -1);
      (next < 0 ? input : links[Math.min(next, links.length - 1)] || input).focus();
    };
    document.addEventListener("keydown", function (e) {
      if (box.open || e.altKey || /^(INPUT|TEXTAREA|SELECT)$/.test(document.activeElement.tagName)) return;
      if ((e.key === "/" && !e.ctrlKey && !e.metaKey) || (e.key.toLowerCase() === "k" && (e.ctrlKey || e.metaKey))) {
        e.preventDefault();
        open();
      }
    });
  }

  // Links to the sections of this chapter. Only wide windows have room to show it.
  function onThisPage() {
    const toc = one("#toc");
    if (!toc) return;
    const openTier = function (heading) {
      const tier = heading && heading.closest(".tier");
      if (tier) tier.open = true;
    };
    const items = [];
    let chosen = null;              // a clicked link stays marked until the reader scrolls
    const links = all("main > h2, main > .tier > summary > h2").map(function (heading) {
      const link = make("a", { href: "#" + heading.id, textContent: heading.textContent });
      const folded = heading.closest(".tier");
      link.onclick = function () { openTier(heading); chosen = link; mark(); };
      items.push(make("li", { className: folded ? "folded" : "" }, link));
      return [heading, link];
    });
    if (!links.length) return;
    toc.replaceChildren(make("h2", { textContent: "On this page" }), make("ol", {}, ...items));
    toc.hidden = false;
    const toHash = function () {
      const place = location.hash && document.getElementById(decodeURIComponent(location.hash.slice(1)));
      const shut = place && place.closest(".tier:not([open])");
      openTier(place);
      if (shut) place.scrollIntoView();
    };
    toHash();
    addEventListener("hashchange", toHash);
    const mark = function () {
      const shown = links.filter(([heading]) => heading.getClientRects().length);
      const atEnd = scrollY > 0 && innerHeight + scrollY >= root.scrollHeight - 2;
      const here = chosen ? links.find((pair) => pair[1] === chosen) : atEnd ? shown[shown.length - 1]
        : shown.filter(([heading]) => heading.getBoundingClientRect().top < innerHeight * 0.3).pop();
      links.forEach(function (pair) {
        if (pair === here) pair[1].setAttribute("aria-current", "true");
        else pair[1].removeAttribute("aria-current");
      });
    };
    ["wheel", "touchmove", "keydown", "pointerdown"].forEach(function (name) {
      addEventListener(name, () => { chosen = null; }, { passive: true });
    });
    let waiting = false;
    addEventListener("scroll", function () {
      if (waiting) return;
      waiting = true;
      requestAnimationFrame(() => { waiting = false; mark(); });
    }, { passive: true });
    mark();
  }

  // The exercises of this chapter, with their points.
  function taskList() {
    const card = one("#tasks");
    if (!card) return;
    const rows = all("main section[id^=ex]").map(function (box) {
      const tick = one("input[data-task]", box), head = one(".box-head", box);
      const li = make("li", { className: tick ? "" : "none" }, make("span", { className: "num" }),
        make("a", { href: "#" + box.id, textContent: one(".box-title", head).textContent }));
      if (tick) {
        li.dataset.done = tick.dataset.task;
        li.append(make("span", { className: "points", textContent: "+" + tick.dataset.points }));
      }
      return li;
    });
    if (!rows.length) return;
    card.append(make("h2", { textContent: "Exercises" }), make("ol", {}, ...rows));
    card.hidden = false;
  }

  function ticks() {
    all("input[data-read]").forEach(function (box) {
      box.checked = !!saved.read[box.dataset.read];
      box.onchange = function () {
        if (box.checked) saved.read[box.dataset.read] = 1; else delete saved.read[box.dataset.read];
        save(); markRead(); progress();
      };
    });
    all("input[data-task]").forEach(function (box) {
      const id = box.dataset.task;
      box.checked = !!saved.tasks[id];
      box.onchange = function () {
        if (box.checked) saved.tasks[id] = { points: +box.dataset.points, kind: box.dataset.kind };
        else delete saved.tasks[id];
        save(); progress();
      };
    });
    const reset = one("#reset");
    if (reset) reset.onclick = function () {
      if (!confirm("Delete your ticks, points and badges on this computer?")) return;
      saved.read = {};
      saved.tasks = {};
      save(); markRead(); progress();
      one("#reset-note").textContent = "Your progress was reset.";
    };
  }

  function progress() {
    const parts = window.BOOK ? window.BOOK.parts : [];
    const written = routeSlugs();                           // all chapters, or those of the route
    const done = written.filter((slug) => saved.read[slug]).length;
    const points = Object.values(saved.tasks).reduce((sum, t) => sum + t.points, 0);
    one("#progress").textContent = `${done}/${written.length} read, ${points} points`
      + (canSave ? "" : " (not saved)");
    one("#progress").title = canSave ? "Chapters read and points earned"
      : "This browser does not let the page save your progress.";
    all(".progress-card").forEach(function (card) {
      const bar = make("i");
      bar.style.width = (written.length ? 100 * done / written.length : 0) + "%";
      const track = make("span", { className: "track-bar" }, bar);
      track.setAttribute("aria-hidden", "true");
      card.replaceChildren(make("h2", { textContent: `${done} of ${written.length} chapters read`
        + (saved.route ? " on your route" : "") }),
        make("p", { textContent: `${points} points` + (canSave ? "" : ", not saved") }), track);
    });
    all("[data-done]").forEach((li) => li.classList.toggle("read", !!saved.tasks[li.dataset.done]));
    const badges = one("#badges");
    if (badges) {
      const won = Object.keys(saved.tasks).filter((id) => saved.tasks[id].kind === "project")
        .map((id) => +id.slice(0, 2));
      badges.replaceChildren(...parts.filter((p) => /^(Part|Final)/.test(p.title)).map(function (p) {
        const has = won.includes(+p.chapters[0][0].slice(0, 2));
        return make("li", { className: has ? "won" : "", textContent: (has ? "✓ " : "") + p.title
          });
      }));
    }
  }

  function copyButtons() {
    all(".copy").forEach(function (button) {
      button.onclick = function () {
        const text = button.dataset.copy
          || all(".ln", button.closest("figure")).map((l) => l.textContent.replace(/\n$/, "").trimEnd()).join("\n") + "\n";
        const say = function (word) {
          button.textContent = word;
          setTimeout(() => { button.textContent = "Copy"; }, 1500);
        };
        const oldWay = function () {
          const area = make("textarea", { value: text });
          document.body.append(area);
          area.select();
          const worked = document.execCommand("copy");
          area.remove();
          button.focus();
          say(worked ? "Copied" : "Press Ctrl+C");
        };
        if (navigator.clipboard) navigator.clipboard.writeText(text).then(() => say("Copied"), oldWay);
        else oldWay();
      };
    });
  }

  // ---- Activities
  function quiz(box) {
    const check = one(".btn", box), options = all(".opt", box), why = one(".why", box);
    why.hidden = true;
    options.forEach((o) => { one("input", o).onchange = () => { check.disabled = false; }; });
    check.onclick = function () {
      const chosen = options.find((o) => one("input", o).checked);
      const right = chosen.dataset.ok === "1";
      options.forEach(function (o) {
        o.classList.remove("right", "wrong");
        one(".fb", o).hidden = true;
      });
      chosen.classList.add(right ? "right" : "wrong");
      one(".fb", chosen).hidden = !one(".fb", chosen).textContent;
      verdict(box, right, right ? "Correct." : "Not quite. Try again, or open the explanation.");
      why.hidden = false;
      if (right) why.open = true;
    };
  }

  function predict(box) {
    const tidy = (s) => s.split("\n").map((l) => l.trimEnd()).join("\n").trim();
    one(".btn", box).onclick = function () {
      const guess = tidy(one("textarea", box).value);
      if (!guess) return verdict(box, false, "Type a guess first. A wrong guess still helps you learn.");
      const right = guess === tidy(one("samp", box).textContent);
      verdict(box, right, right ? "Exactly right." : "Different from the recorded output. Compare the two.");
      one("details", box).open = true;
    };
  }

  // Back and Next buttons for anything with numbered stages.
  function stepper(count, show) {
    let at = 0;
    const back = make("button", { type: "button", className: "btn quiet", textContent: "Back" });
    const next = make("button", { type: "button", className: "btn", textContent: "Next" });
    const where = make("span", { className: "note" });
    where.setAttribute("role", "status");
    const go = function (to) {
      at = to;
      back.disabled = at === 0;
      next.disabled = at === count - 1;
      where.textContent = `Step ${at + 1} of ${count}`;
      show(at);
    };
    back.onclick = () => go(at - 1);
    next.onclick = () => go(at + 1);
    return { bar: make("div", {}, back, next, where), go };
  }

  function steps(box) {
    const table = one("table", box), rows = all("tbody tr", table), lines = all(".ln", box);
    const names = all("thead th", table).slice(1, -1).map((th) => th.innerHTML);
    const cells = rows.map((r) => all("td", r));
    const vars = make("div", { className: "vars" }), note = make("p");
    const nav = stepper(rows.length, function (i) {
      const line = rows[i].dataset.line;
      lines.forEach((l) => l.classList.toggle("now", l.dataset.n === line));
      vars.replaceChildren(...names.map(function (name, v) {
        const value = cells[i][v + 1].textContent;
        const changed = i > 0 && value !== cells[i - 1][v + 1].textContent;
        const card = make("div", { className: "var" + (changed ? " changed" : ""), innerHTML: name });
        card.append(make("b", { textContent: value === "-" ? "not here" : value }));
        return card;
      }));
      note.innerHTML = `<strong>Line ${line}:</strong> ` + cells[i][cells[i].length - 1].innerHTML;
    });
    table.replaceWith(nav.bar, vars, note);
    nav.go(0);
  }

  let markers = 0;
  function memory(box) {
    const stages = all(".stage", box);
    if (stages.length > 1) {
      const nav = stepper(stages.length, function (i) {
        stages.forEach((s, n) => { s.hidden = n !== i; });
        arrows(stages[i]);
      });
      stages[0].before(nav.bar);
      nav.go(0);
    }
    const draw = () => stages.filter((s) => !s.hidden).forEach(arrows);
    draw();
    window.addEventListener("resize", draw);
    // Sizes are zero inside a closed section, so draw again when one opens.
    for (let d = box.closest("details"); d; d = d.parentElement.closest("details")) {
      d.addEventListener("toggle", draw);
    }
  }

  function arrows(stage) {
    const mem = one(".mem", stage), area = mem.getBoundingClientRect();
    const old = one("svg", mem);
    if (old) old.remove();
    const pointers = all("tr[data-to]", mem);
    if (!pointers.length || !area.width) return;
    const id = "tip" + (++markers);
    const paths = pointers.map(function (row, i) {
      const from = row.getBoundingClientRect();
      const to = one(`tr[data-id="${row.dataset.to}"]`, mem).getBoundingClientRect();
      const x = from.right - area.left, y1 = from.top + from.height / 2 - area.top;
      const y2 = to.top + to.height / 2 - area.top;
      const bend = Math.min(area.width - x - 4, 18 + 12 * i) * 1.3;
      return `<path d="M${x} ${y1} C${x + bend} ${y1} ${x + bend} ${y2} ${x + 7} ${y2}" marker-end="url(#${id})"/>`;
    });
    mem.insertAdjacentHTML("beforeend", `<svg aria-hidden="true"><defs><marker id="${id}" viewBox="0 0 8 8"
      refX="1" refY="4" markerWidth="4.5" markerHeight="4.5" orient="auto"><path d="M0 0L8 4L0 8z"/></marker></defs>${paths.join("")}</svg>`);
  }

  function findBug(box) {
    const notes = JSON.parse(box.dataset.notes), why = one(".why", box);
    all(".lines button", box).forEach(function (button) {
      button.onclick = function () {
        const right = button.dataset.n === box.dataset.right;
        const holder = make("span", { innerHTML: notes[button.dataset.n] || "" });
        verdict(box, right, `Line ${button.dataset.n}. ` + (right ? "You found it."
          : holder.textContent || "Not this one. Follow the values step by step."));
        if (right) { button.classList.add("right"); why.open = true; }
      };
    });
  }

  function reorder(box) {
    const list = one("ol", box);
    all("li", list).forEach(function (item) {
      const [up, down] = all("button", item);
      up.onclick = function () {
        if (item.previousElementSibling) item.previousElementSibling.before(item);
        up.focus();
      };
      down.onclick = function () {
        if (item.nextElementSibling) item.nextElementSibling.after(item);
        down.focus();
      };
    });
    const text = (items) => items.map((li) => one("code", li).textContent.trim());
    one(".btn", box).onclick = function () {
      const items = all("li", list);
      const now = text(items);
      const goal = text(items.slice().sort((a, b) => a.dataset.pos - b.dataset.pos));
      const wrong = now.findIndex((line, i) => line !== goal[i]);
      verdict(box, wrong < 0, wrong < 0 ? "That is the right order."
        : wrong === 0 ? "Not yet. A different line comes first." : `Not yet. The first ${wrong === 1 ? "line is" : wrong + " lines are"} right.`);
    };
  }

  function bits(box) {
    const data = JSON.parse(box.dataset.bits), ui = one(".bits-ui", box);
    const width = data.width, full = 2 ** width - 1;
    const names = data.names ? data.names.split(/\s+/) : [];
    const hex = (n) => "0x" + n.toString(16).toUpperCase().padStart(width / 4, "0");
    const state = { value: data.value, mask: data.mask };
    const verdictLine = make("p", { className: "verdict" });
    verdictLine.setAttribute("role", "status");
    const rows = [], info = make("p");

    function row(key, title) {
      const label = make("p", { className: "note" });
      const holder = make("div", { className: "bits-row" });
      const buttons = [];
      for (let i = width - 1; i >= 0; i--) {
        const name = names[width - 1 - i];
        const digit = make("span");
        const button = make("button", { type: "button" }, make("small", { textContent: i }), digit);
        if (name && name !== "-") button.append(make("small", { textContent: name }));
        button.onclick = function () { state[key] = (state[key] ^ 2 ** i) >>> 0; show(); };
        buttons.push([i, button, digit]);
        holder.append(button);
      }
      ui.append(label, holder);
      rows.push(function () {
        label.textContent = `${title}: ${hex(state[key])} = ${state[key]}`;
        buttons.forEach(function ([i, button, digit]) {
          const on = (state[key] >>> i) & 1;
          button.className = "bit" + (on ? " on" : "");
          digit.textContent = on;
          button.setAttribute("aria-label", `${title} bit ${i} is ${on}`);
        });
      });
    }

    function show() {
      rows.forEach((draw) => draw());
      const signed = state.value > full / 2 ? state.value - 2 ** width : state.value;
      info.textContent = `As a signed ${width}-bit number (two's complement): ${signed}`;
      if ("goal" in data) {
        const done = state.value === data.goal;
        verdictLine.className = "verdict" + (done ? " good" : "");
        verdictLine.textContent = done ? "✓ You reached the goal." : `Goal: ${hex(data.goal)}`;
      }
    }

    ui.replaceChildren();
    row("value", "Value");
    if ("mask" in data) {
      row("mask", "Mask");
      const ops = [["value | mask", (v, m) => v | m], ["value & mask", (v, m) => v & m],
        ["value ^ mask", (v, m) => v ^ m], ["value & ~mask", (v, m) => v & ~m]];
      ui.append(make("div", {}, ...ops.map(([name, run]) => make("button", { type: "button",
        className: "btn quiet", textContent: name,
        onclick() { state.value = (run(state.value, state.mask) & full) >>> 0; show(); } }))));
    }
    ui.append(info, make("button", { type: "button", className: "btn quiet", textContent: "Start again",
      onclick() { state.value = data.value; state.mask = data.mask; show(); } }), verdictLine);
    show();
  }

  // Hints appear one at a time, and the solution after the last hint has been opened.
  function hints(box) {
    const chain = Array.from(box.children).filter((el) => el.matches(".hint, .solution"));
    if (!chain.some((el) => el.matches(".hint"))) return;
    chain.forEach(function (el, i) {
      if (el.matches(".hint")) one("summary", el).textContent = "Hint " + (i + 1);
      el.hidden = i > 0;
      el.addEventListener("toggle", () => { if (el.open && chain[i + 1]) chain[i + 1].hidden = false; });
    });
  }
})();

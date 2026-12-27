(function () {
	"use strict";

	var NS = "http://www.w3.org/2000/svg";
	var CSSV = getComputedStyle(document.documentElement);
	function cssVar(name) { return CSSV.getPropertyValue(name).trim(); }
	function $(id) { return document.getElementById(id); }
	function svgEl(tag, attrs, parent) {
		var el = document.createElementNS(NS, tag);
		Object.keys(attrs || {}).forEach(function (k) { el.setAttribute(k, attrs[k]); });
		if (parent)
			parent.appendChild(el);
		return el;
	}
	function codeClass(code) {
		var c = String(code).charAt(0);
		return "s" + (c >= "2" && c <= "5" ? c : "5");
	}
	function restartClass(el, cls) {
		el.classList.remove(cls);
		void el.getBoundingClientRect();
		el.classList.add(cls);
	}

	/* moves <el> along <path> in <dur> ms (eased); calls done() at the end */
	function travel(el, path, dur, rev, done) {
		var len = path.getTotalLength();
		var t0 = null;
		function frame(ts) {
			if (el._dead)
				return;
			if (t0 === null)
				t0 = ts;
			var k = Math.min(1, (ts - t0) / dur);
			var e = k < 0.5 ? 2 * k * k : 1 - Math.pow(-2 * k + 2, 2) / 2;
			var p = path.getPointAtLength(len * (rev ? 1 - e : e));
			el.setAttribute("transform", "translate(" + p.x + "," + p.y + ")");
			if (k < 1)
				requestAnimationFrame(frame);
			else if (done)
				done();
		}
		requestAnimationFrame(frame);
	}

	/* =====================================================================
	 * 1. MAIN STAGE
	 * ===================================================================== */
	var stage = $("stage");
	var pkLayer = $("packets");
	var badgeLayer = $("badges");
	var caption = $("caption");
	var overlay = $("stage-ov");
	var SPEED = 420;
	var COLORS = { GET: cssVar("--cyan"), POST: cssVar("--amber"), PUT: cssVar("--violet"), DELETE: cssVar("--red"), TCP: cssVar("--muted") };
	var packets = [];
	var running = false;
	var focus = false;
	var timers = [];
	var liveCount = {};

	function later(fn, ms) { timers.push(setTimeout(fn, ms)); }
	function node(id) { return $("n-" + id); }
	function say(text, color) {
		caption.style.setProperty("--cc", color || cssVar("--ink"));
		caption.innerHTML = text || "&nbsp;";
	}

	function hit(id, fail) {
		var n = node(id);
		if (!n)
			return;
		restartClass(n, "hit");
		if (fail)
			n.classList.add("fail");
		setTimeout(function () { n.classList.remove("hit", "fail"); }, fail ? 1400 : 600);
	}

	function setLive(wire, on, color) {
		var k = wire.id;
		liveCount[k] = (liveCount[k] || 0) + (on ? 1 : -1);
		wire.style.setProperty("--live", color);
		wire.classList.toggle("live", liveCount[k] > 0);
	}

	function badge(code) {
		var pos = svgEl("g", { transform: "translate(90,118)" }, badgeLayer);
		var g = svgEl("g", { "class": "badge " + codeClass(code) }, pos);
		svgEl("rect", { x: -34, y: -18, width: 68, height: 36, rx: 12 }, g);
		svgEl("text", { y: 6 }, g).textContent = code;
		setTimeout(function () { pos.remove(); }, 2300);
	}

	function L(w, at, text, opt) {
		opt = opt || {};
		return { w: w, at: at, say: text, rev: !!opt.rev, wait: opt.wait || 0, fail: !!opt.fail, also: opt.also };
	}
	var IN = [L("in", "poll", "poll() → recv()"), L("parse", "parser", "Parser ✓")];
	var BACK = [L("out", "poll", "POLLOUT → send()"), L("in", "client", "", { rev: true })];

	var SCN = [
		{ m: "GET", label: "/", code: 200, legs: IN.concat([L("route", "routing", "location /"), L("fs", "fs", "index.html"), L("fsr", "resp", "200 OK")], BACK) },
		{ m: "GET", label: "hello.py", code: 200, legs: IN.concat([L("route", "routing", ".py → CGI"), L("cgi", "cgi", "fork + execve", { wait: 700 }), L("cgir", "resp", "stdout → 200")], BACK) },
		{ m: "POST", label: "upload", code: 201, legs: IN.concat([L("route", "routing", "location /uploads"), L("fs", "fs", "guarda ficheiro"), L("fsr", "resp", "201 Created")], BACK) },
		{ m: "DELETE", label: "upload", code: 204, legs: IN.concat([L("route", "routing", "location /uploads"), L("fs", "fs", "apaga ficheiro"), L("fsr", "resp", "204")], BACK) },
		{ m: "GET", label: "/nada", code: 404, legs: IN.concat([L("route", "routing", "location /"), L("fs", "fs", "não existe", { fail: true }), L("fsr", "resp", "404 + error_page")], BACK) },
		{ m: "GET", label: "/old-page", code: 301, legs: IN.concat([L("route", "routing", "return 301"), L("rerr", "resp", "301 → /new-page")], BACK) },
		{ m: "DELETE", label: "/", code: 405, legs: IN.concat([L("route", "routing", "método ✕", { fail: true }), L("rerr", "resp", "405")], BACK) },
		{ m: "PUT", label: "/", code: 501, legs: [L("in", "poll", "poll() → recv()"), L("parse", "parser", "PUT ✕", { fail: true }), L("perr", "resp", "501")].concat(BACK) },
		{ m: "POST", label: "20 MB", code: 413, legs: [L("in", "poll", "poll() → recv()"), L("parse", "parser", "body > 10M", { fail: true }), L("perr", "resp", "413")].concat(BACK) },
		{ m: "GET", label: "hang.py", code: 504, legs: IN.concat([L("route", "routing", ".py → CGI"), L("cgi", "cgi", "hang.py …", { wait: 1800, also: "timer" }), L("cgir", "resp", "5 s → kill → 504", { fail: true })], BACK) },
		{ m: "TCP", label: "mudo", code: 408, legs: [L("in", "poll", "accept()"), L(null, "timer", "30 s em silêncio", { wait: 1400 }), L("out", "resp", "408", { rev: true, fail: true })].concat(BACK) }
	];
	var AUTO = [0, 1, 2, 3, 4, 0, 5, 6, 0, 1];

	function finish(pk) {
		pk.g._dead = true;
		pk.g.remove();
		packets.splice(packets.indexOf(pk), 1);
		badge(pk.code);
		if (pk.focus)
			setTimeout(function () { focus = false; say(running ? "∞ poll() atende todos" : ""); }, 1200);
	}

	function step(pk, i) {
		if (pk.g._dead)
			return;
		if (i >= pk.legs.length)
			return finish(pk);
		var leg = pk.legs[i];
		var arrive = function () {
			hit(leg.at, leg.fail);
			if (leg.also)
				hit(leg.also);
			if (pk.focus && leg.say)
				say(leg.say, leg.fail ? cssVar("--red") : pk.color);
			setTimeout(function () { step(pk, i + 1); }, 180 + leg.wait);
		};
		if (!leg.w)
			return arrive();
		var wire = $("w-" + leg.w);
		setLive(wire, true, pk.color);
		travel(pk.g, wire, Math.max(260, wire.getTotalLength() / SPEED * 1000), leg.rev, function () {
			setLive(wire, false, pk.color);
			arrive();
		});
	}

	function launch(scn, isFocus) {
		if (isFocus) {
			clearPackets();
			focus = true;
		}
		var color = COLORS[scn.m] || COLORS.GET;
		var g = svgEl("g", { "class": "pk", transform: "translate(134,180)" }, pkLayer);
		svgEl("circle", { r: 10, fill: color }, g);
		svgEl("text", { y: -16, fill: color }, g).textContent = scn.m;
		var pk = { g: g, legs: scn.legs, code: scn.code, color: color, focus: isFocus };
		packets.push(pk);
		if (isFocus)
			say(scn.m + " " + scn.label, color);
		step(pk, 0);
	}

	function clearPackets() {
		packets.forEach(function (pk) { pk.g._dead = true; pk.g.remove(); });
		packets = [];
		liveCount = {};
		Array.prototype.forEach.call(stage.querySelectorAll(".wire.live"), function (w) { w.classList.remove("live"); });
	}

	function stopAll() {
		running = false;
		focus = false;
		timers.forEach(clearTimeout);
		timers = [];
		clearPackets();
	}

	function boot() {
		stopAll();
		overlay.classList.remove("show");
		stage.setAttribute("class", "stage off");
		Array.prototype.forEach.call(stage.querySelectorAll(".lit"), function (el) { el.classList.remove("lit"); });
		node("config").classList.add("lit");
		say("① ler config", cssVar("--violet"));
		later(function () {
			$("w-boot").classList.add("lit");
			node("poll").classList.add("lit");
			say("② abrir sockets", cssVar("--violet"));
		}, 900);
		later(function () { say("③ poll() ∞", cssVar("--cyan")); }, 1700);
		later(function () {
			stage.classList.remove("off");
			running = true;
			say("∞ poll() atende todos");
		}, 2400);
	}

	function halt(title, sub, fatal) {
		stopAll();
		stage.classList.add(fatal ? "fatal" : "dead");
		if (fatal)
			stage.classList.add("off");
		$("ov-title").textContent = title;
		$("ov-sub").textContent = sub;
		overlay.classList.add("show");
		say("");
	}

	setInterval(function () {
		if (running && !focus && packets.length < 3 && !document.hidden)
			launch(SCN[AUTO[Math.floor(Math.random() * AUTO.length)]], false);
	}, 1300);

	var chips = $("chips");
	SCN.forEach(function (scn) {
		var b = document.createElement("button");
		b.type = "button";
		b.innerHTML = "<b style=\"color:" + COLORS[scn.m] + "\">" + scn.m + "</b>" + scn.label +
			" <em class=\"" + codeClass(scn.code) + "\">" + scn.code + "</em>";
		b.addEventListener("click", function () {
			if (!running)
				return;
			launch(scn, true);
		});
		chips.appendChild(b);
	});
	[["■ Ctrl+C", function () { halt("■ fim", "sinal · Ctrl+C", false); }],
	 ["✕ config", function () { halt("exit 1", "config inválida", true); }]].forEach(function (c) {
		var b = document.createElement("button");
		b.type = "button";
		b.className = "stop";
		b.textContent = c[0];
		b.addEventListener("click", c[1]);
		chips.appendChild(b);
	});
	$("ov-btn").addEventListener("click", boot);

	/* =====================================================================
	 * 2. TESTER (real requests to this server)
	 * ===================================================================== */
	var tMethod = "GET";
	var tPath = $("t-path");
	var tBody = $("t-body");
	var tSend = $("t-send");

	function setMethod(m) {
		tMethod = m;
		Array.prototype.forEach.call(document.querySelectorAll("#t-methods button"), function (b) {
			b.classList.toggle("on", b.getAttribute("data-m") === m);
		});
		tBody.disabled = !(m === "POST" || m === "PUT");
	}

	function realLegs(m, path, code) {
		var c = String(code);
		var legs = [L("in", "poll", "poll() → recv()")];
		if (m === "PUT" || c === "501" || c === "413" || c === "400" || c === "505")
			return legs.concat([L("parse", "parser", m + " ✕", { fail: true }), L("perr", "resp", c)], BACK);
		legs.push(L("parse", "parser", "Parser ✓"));
		if (c === "3xx" || c === "405")
			return legs.concat([L("route", "routing", c === "405" ? "método ✕" : "return 3xx", { fail: c === "405" }), L("rerr", "resp", c)], BACK);
		if (/^\/cgi-bin\/[^?]+\.py/.test(path))
			return legs.concat([L("route", "routing", ".py → CGI"), L("cgi", "cgi", "fork + execve", { wait: 400, fail: c.charAt(0) === "5" }), L("cgir", "resp", c)], BACK);
		return legs.concat([L("route", "routing", "location"), L("fs", "fs", m === "DELETE" ? "apaga" : (m === "POST" ? "guarda" : "lê"), { fail: c.charAt(0) !== "2" }), L("fsr", "resp", c)], BACK);
	}

	var NAMES = { client: "cliente", poll: "poll()", timer: "timeout", parser: "Parser", routing: "Routing", fs: "FileSystem", cgi: "CGI", resp: "Resposta" };
	var NODE_COLOR = { client: "--ink", poll: "--cyan", timer: "--cyan", parser: "--amber", routing: "--pink", fs: "--green", cgi: "--orange", resp: "--blue" };
	var tImg = $("t-img");
	var tTimer = null;

	/* path of the request through the server, drawn inside the tester */
	function drawTrace(legs) {
		var box = $("t-trace");
		var seen = ["client"];
		var failed = {};
		box.innerHTML = "";
		legs.forEach(function (leg) {
			if (leg.fail)
				failed[leg.at] = true;
			if (seen.indexOf(leg.at) < 0 && leg.at !== "client")
				seen.push(leg.at);
		});
		seen.forEach(function (n, i) {
			var s = document.createElement("span");
			s.textContent = NAMES[n];
			s.style.setProperty("--c", cssVar(failed[n] ? "--red" : NODE_COLOR[n]));
			s.style.animationDelay = (i * 0.12) + "s";
			if (failed[n])
				s.className = "fail";
			box.appendChild(s);
		});
	}

	function showResult(code, text, ms, head, body) {
		var em = $("t-code");
		em.className = codeClass(code);
		em.textContent = code;
		$("t-text").textContent = text;
		$("t-time").textContent = ms;
		$("t-head").textContent = head;
		$("t-out").textContent = body;
	}

	function waiting(on, t0) {
		clearInterval(tTimer);
		if (on)
			tTimer = setInterval(function () {
				$("t-time").textContent = ((performance.now() - t0) / 1000).toFixed(1) + " s";
			}, 100);
	}

	/* text bodies are shown as text, images as a preview, anything else as a size */
	function showBody(res, done) {
		var type = res.headers.get("content-type") || "";
		tImg.hidden = true;
		if (/^image\//.test(type))
			return res.blob().then(function (blob) {
				tImg.src = URL.createObjectURL(blob);
				tImg.hidden = false;
				done("");
			});
		if (type && !/^text\/|javascript|json|xml/.test(type))
			return res.arrayBuffer().then(function (buf) { done("[binário · " + buf.byteLength + " bytes]"); });
		return res.text().then(function (txt) { done(txt.length > 3000 ? txt.slice(0, 3000) + "\n…" : txt); });
	}

	/* the browser hides the Location of a manual redirect: follow it once to show where it goes */
	function redirectTarget(path, done) {
		fetch(path, { cache: "no-store" }).then(function (res) {
			done("→ " + new URL(res.url).pathname + " (" + res.status + ")");
		}).catch(function () { done("redirect"); });
	}

	function finishTest(m, path, code, text, t0, head, body) {
		waiting(false);
		var legs = realLegs(m, path, code);
		showResult(code, text, Math.round(performance.now() - t0) + " ms", head, body);
		drawTrace(legs);
		if (running)
			launch({ m: m, label: path, code: code, legs: legs }, true);
		tSend.disabled = false;
	}

	function sendTest() {
		var path = tPath.value.trim() || "/";
		var m = tMethod;
		var opts = { method: m, redirect: "manual", cache: "no-store" };
		var t0 = performance.now();
		if (path.charAt(0) !== "/" && !/^https?:/.test(path))
			path = "/" + path;
		if (m === "POST" || m === "PUT")
			opts.body = tBody.value;
		tSend.disabled = true;
		tImg.hidden = true;
		$("t-trace").innerHTML = "";
		showResult("…", m + " " + path, "", "", "");
		waiting(true, t0);
		fetch(path, opts).then(function (res) {
			var head = [];
			res.headers.forEach(function (v, k) { head.push(k + ": " + v); });
			if (res.type === "opaqueredirect")
				return redirectTarget(path, function (where) { finishTest(m, path, "3xx", where, t0, "", ""); });
			return showBody(res, function (body) {
				finishTest(m, path, res.status, res.statusText, t0, head.join("\n"), body);
			});
		}).catch(function () {
			waiting(false);
			showResult("✕", "sem resposta do servidor", "", "", "");
			tSend.disabled = false;
		});
	}

	Array.prototype.forEach.call(document.querySelectorAll("#t-methods button"), function (b) {
		b.addEventListener("click", function () { setMethod(b.getAttribute("data-m")); });
	});
	Array.prototype.forEach.call(document.querySelectorAll("#t-presets button"), function (b) {
		b.addEventListener("click", function () {
			setMethod(b.getAttribute("data-m"));
			tPath.value = b.getAttribute("data-p");
			tBody.value = b.getAttribute("data-b") || "";
			sendTest();
		});
	});
	tSend.addEventListener("click", sendTest);
	tPath.addEventListener("keydown", function (e) { if (e.key === "Enter") sendTest(); });
	setMethod("GET");

	/* =====================================================================
	 * 3. LOOP — client state machine
	 * ===================================================================== */
	(function () {
		var token = $("s-token");
		var seq = [["s-1", "st-read"], ["s-skip", "st-send"], ["s-keep", "st-read"], ["s-2", "st-cgi"], ["s-3", "st-send"], ["s-close", "st-close"]];
		function mark(id) {
			Array.prototype.forEach.call(document.querySelectorAll("#states .st"), function (s) { s.classList.toggle("cur", s.id === id); });
		}
		function run(i) {
			if (i >= seq.length) {
				mark("st-acc");
				token.setAttribute("transform", "translate(150,115)");
				return setTimeout(function () { run(0); }, 1200);
			}
			travel(token, $(seq[i][0]), 900, false, function () {
				mark(seq[i][1]);
				setTimeout(function () { run(i + 1); }, 700);
			});
		}
		mark("st-acc");
		token.setAttribute("transform", "translate(150,115)");
		setTimeout(function () { run(0); }, 800);
	})();

	/* =====================================================================
	 * 4. PARSER — bytes arrive, the state machine follows
	 * ===================================================================== */
	(function () {
		var lines = document.querySelectorAll("#preq .ln");
		var code = $("f-code");
		var SCRIPTS = [
			{ text: ["POST /uploads/a.txt HTTP/1.1", "Host: localhost:8080", "Content-Length: 5", "␍␊", "hello"],
			  frames: [[0, "f-rl"], [1, "f-h"], [2, "f-h"], [3, "f-h"], [4, "f-b"], [-1, "f-ok"]] },
			{ text: ["GET / HTTP/1.0", "", "", "", ""],
			  frames: [[0, "f-rl"], [-2, "f-ko", "505"]] },
			{ text: ["POST /uploads/big HTTP/1.1", "Host: localhost:8080", "Content-Length: 20971520", "", ""],
			  frames: [[0, "f-rl"], [1, "f-h"], [2, "f-h"], [-2, "f-ko", "413"]] }
		];
		var si = 0;
		function state(id) {
			Array.prototype.forEach.call(document.querySelectorAll(".fsm .f"), function (f) { f.classList.toggle("cur", f.id === id); });
		}
		function play() {
			var s = SCRIPTS[si];
			var last = 0;
			Array.prototype.forEach.call(lines, function (ln, i) { ln.textContent = s.text[i]; ln.className = "ln"; });
			state("");
			s.frames.forEach(function (fr, k) {
				setTimeout(function () {
					Array.prototype.forEach.call(lines, function (ln) { ln.classList.remove("cur"); });
					if (fr[0] >= 0) {
						lines[fr[0]].classList.add("show", "cur");
						last = fr[0];
					}
					if (fr[0] === -2)
						lines[last].classList.add("bad");
					if (fr[2])
						code.textContent = fr[2];
					state(fr[1]);
				}, 300 + k * 850);
			});
			setTimeout(function () { si = (si + 1) % SCRIPTS.length; play(); }, 300 + s.frames.length * 850 + 1600);
		}
		play();
	})();

	/* =====================================================================
	 * 5. ROUTING — packets fall through the gates
	 * ===================================================================== */
	(function () {
		var pk = $("g-pk");
		var label = $("g-pk-t");
		var RUNS = [{ t: "sem match", exit: 0 }, { t: "/old-page", exit: 1 }, { t: "DELETE /", exit: 2 }, { t: "/hello.py", exit: 3 }, { t: "/index.html", exit: 4 }];
		var ri = 0;
		function gate(i) {
			Array.prototype.forEach.call(document.querySelectorAll("#gates .gate"), function (g, k) { g.classList.toggle("cur", k === i); });
		}
		function leg(k, run) {
			if (k === run.exit) {
				var path = run.exit === 4 ? $("g-4") : $("x-" + k);
				return travel(pk, path, 600, false, function () {
					gate(-1);
					restartClass($("ex-" + run.exit), "cur");
					setTimeout(next, 1300);
				});
			}
			travel(pk, $("g-" + (k + 1)), 550, false, function () { gate(k + 1); leg(k + 1, run); });
		}
		function next() {
			var run = RUNS[ri];
			ri = (ri + 1) % RUNS.length;
			label.textContent = run.t;
			pk.setAttribute("transform", "translate(30,100)");
			travel(pk, $("g-0"), 600, false, function () { gate(0); leg(0, run); });
		}
		next();
	})();

	/* =====================================================================
	 * 6. CGI — normal run vs. timeout
	 * ===================================================================== */
	(function () {
		var svg = $("cgi-svg");
		function ok() {
			svg.setAttribute("class", "cgi ok-mode");
			setTimeout(ko, 3500);
		}
		function ko() {
			svg.setAttribute("class", "cgi");
			void svg.getBoundingClientRect();
			svg.setAttribute("class", "cgi ko-mode");
			setTimeout(function () { svg.classList.add("killed"); }, 5000);
			setTimeout(ok, 7600);
		}
		ok();
	})();

	/* =====================================================================
	 * 7. FIM — causes that close a connection
	 * ===================================================================== */
	(function () {
		var sock = $("e-sock");
		var i = 0;
		function cycle() {
			var cause = $("ec-" + i);
			var wire = $("e-" + i);
			cause.classList.add("cur");
			wire.style.setProperty("--live", cssVar("--red"));
			wire.classList.add("live");
			setTimeout(function () { sock.classList.add("dead"); }, 700);
			setTimeout(function () {
				cause.classList.remove("cur");
				wire.classList.remove("live");
				sock.classList.remove("dead");
				i = (i + 1) % 4;
				setTimeout(cycle, 400);
			}, 1800);
		}
		cycle();
	})();

	boot();
})();

(function () {
	"use strict";

	/* ---------------------------------------------------------------
	 * Edges of the request map: [from, to, route?, depth?]
	 * route "over"/"under" = arc above/below the other nodes
	 * --------------------------------------------------------------- */
	var EDGES = [
		["client", "poll"], ["poll", "recv"], ["poll", "timer"], ["recv", "parser"],
		["parser", "routing"], ["parser", "error"],
		["routing", "cgi"], ["routing", "fs"], ["routing", "redirect"], ["routing", "error"],
		["cgi", "poll", "over"], ["poll", "cgi"], ["fs", "error"], ["timer", "error"],
		["cgi", "response"], ["fs", "response"], ["redirect", "response"], ["error", "response"],
		["response", "send"], ["send", "client", "under", 56]
	];

	var HOST = "Host: 127.0.0.1:8080";

	function s(n, t, x, r) { return { n: n, t: t, x: x, r: r || "" }; }

	var IN = [
		s("client", "Envia o pedido", "Liga-se à porta 8080 e envia os bytes."),
		s("poll", "Há dados", "poll() marca POLLIN no fd do cliente.", "EventLoopPoll.cpp"),
		s("recv", "Lê", "recv() lê até 4096 bytes.", "accionForRead()")
	];
	var OUT = [
		s("send", "Envia", "Com POLLOUT, por partes, até ao último byte.", "sendWithPoll()"),
		s("client", "Recebe", "keep-alive: a ligação continua aberta para outro pedido.")
	];
	var PARSED = s("parser", "Pedido completo", "Linha + headers, sem body → FINISHED.", "Parser::parse()");

	var SCENARIOS = [
		{
			m: "GET", p: "/", code: 200,
			req: "GET / HTTP/1.1\n" + HOST + "\n",
			res: "HTTP/1.1 200 OK\nContent-Type: text/html\nContent-Length: N\n\n<!DOCTYPE html>\n<html lang=\"pt\">…",
			steps: IN.concat([
				PARSED,
				s("routing", "location /", "GET permitido · não é CGI → FileSystem.", "Routing::route()"),
				s("fs", "Pasta → index", "www/ é uma pasta → serve html/index.html (esta página).", "serveDirectory()"),
				s("response", "200 OK", "Status + Content-Type + Content-Length + body.", "setHttpStaticResponse()")
			], OUT)
		},
		{
			m: "GET", p: "/cgi-bin/hello.py", code: 200,
			req: "GET /cgi-bin/hello.py HTTP/1.1\n" + HOST + "\n",
			res: "HTTP/1.1 200 OK\nContent-Type: text/html\nContent-Length: 40\n\n<h1>This is a header</h1>\n<p>Hello!</p>",
			steps: IN.concat([
				PARSED,
				s("routing", "location /cgi-bin", ".py está em cgi_ext → CGI.", "Routing::route()"),
				s("cgi", "Lança o script", "pipe() ×2 + fork() + execve(python3 hello.py).", "Routing::handleCGI()"),
				s("poll", "Pipes no poll()", "O cliente deixa de ser lido. Agora vigiam-se os pipes.", "registerCgiFds()"),
				s("cgi", "Lê a saída", "stdout até EOF · waitpid() · separa headers e body.", "Cgi::onReadable()"),
				s("response", "200 OK", "Headers do script + Content-Length do servidor.", "setHttpCgiResponse()")
			], OUT)
		},
		{
			m: "POST", p: "/uploads/ola.txt", code: 201,
			req: "POST /uploads/ola.txt HTTP/1.1\n" + HOST + "\nContent-Length: 5\n\nhello",
			res: "HTTP/1.1 201 Created\nLocation: /uploads/ola.txt\nContent-Type: text/plain\nContent-Length: 13\n\nFile uploaded",
			steps: IN.concat([
				s("parser", "Headers + body", "Content-Length: 5 → lê exatamente 5 bytes.", "Parser::parseFixedBody()"),
				s("routing", "location /uploads", "POST permitido → FileSystem.", "Routing::route()"),
				s("fs", "Guarda", "Escreve www/uploads/ola.txt.", "uploadFile()"),
				s("response", "201 Created", "Com o Location do ficheiro novo.", "setHttpUploadResponse()")
			], OUT)
		},
		{
			m: "DELETE", p: "/uploads/ola.txt", code: 204,
			req: "DELETE /uploads/ola.txt HTTP/1.1\n" + HOST + "\n",
			res: "HTTP/1.1 204 No Content\n\n",
			steps: IN.concat([
				PARSED,
				s("routing", "location /uploads", "DELETE permitido → FileSystem.", "Routing::route()"),
				s("fs", "Apaga", "std::remove(\"www/uploads/ola.txt\").", "deleteFile()"),
				s("response", "204 No Content", "Sem body.", "setHttpDeleteResponse()")
			], OUT)
		},
		{
			m: "GET", p: "/nao-existe", code: 404,
			req: "GET /nao-existe HTTP/1.1\n" + HOST + "\n",
			res: "HTTP/1.1 404 Not Found\nContent-Type: text/html\nContent-Length: N\n\n<h1>ERROU, MISERAVEL!!</h1>",
			steps: IN.concat([
				PARSED,
				s("routing", "location /", "GET permitido → FileSystem.", "Routing::route()"),
				s("fs", "Não existe", "www/nao-existe não está no disco.", "handleFileRequest()"),
				s("error", "404", "Carrega a error_page da config.", "setHttpErrorResponse()"),
				s("response", "404 Not Found", "Body = a página de erro.", "HttpResponse")
			], OUT)
		},
		{
			m: "DELETE", p: "/", code: 405,
			req: "DELETE / HTTP/1.1\n" + HOST + "\n",
			res: "HTTP/1.1 405 Method Not Allowed\nAllow: GET\nContent-Type: text/plain; charset=utf-8\nContent-Length: 22\n\n405 Method Not Allowed",
			steps: IN.concat([
				PARSED,
				s("routing", "Método não permitido", "location / só aceita GET.", "Routing::route()"),
				s("error", "405", "Acrescenta Allow: GET. Sem error_page → texto simples.", "routeErrorHandler()"),
				s("response", "405", "Status + Allow + body curto.", "HttpResponse")
			], OUT)
		},
		{
			m: "GET", p: "/old-page", code: 301,
			req: "GET /old-page HTTP/1.1\n" + HOST + "\n",
			res: "HTTP/1.1 301 Moved Permanently\nLocation: /new-page\nContent-Length: 0\n\n",
			steps: IN.concat([
				PARSED,
				s("routing", "Tem return", "location /old-page → return 301.", "Routing::route()"),
				s("redirect", "Redirige", "Location: /new-page, sem body.", "setHttpRedirectResponse()"),
				s("response", "301", "O browser vai pedir /new-page.", "HttpResponse")
			], OUT)
		},
		{
			m: "POST", p: "20 MB", code: 413,
			req: "POST /uploads/big.bin HTTP/1.1\n" + HOST + "\nContent-Length: 20971520\n\n…",
			res: "HTTP/1.1 413 Content Too Large\nContent-Type: text/plain; charset=utf-8\nContent-Length: 21\n\n413 Content Too Large",
			steps: IN.concat([
				s("parser", "Demasiado grande", "20 MB > client_max_body_size 10M. Nem lê o body.", "Parser::parseHeaders()"),
				s("error", "413", "Responde-se sem passar pelo Routing.", "setHttpErrorResponse()"),
				s("response", "413", "Body curto em texto simples.", "HttpResponse")
			], OUT)
		},
		{
			m: "GET", p: "/cgi-bin/hang.py", code: 504,
			req: "GET /cgi-bin/hang.py HTTP/1.1\n" + HOST + "\n",
			res: "HTTP/1.1 504 Gateway Timeout\nContent-Type: text/plain; charset=utf-8\nContent-Length: 19\n\n504 Gateway Timeout",
			steps: IN.concat([
				PARSED,
				s("routing", "location /cgi-bin", ".py está em cgi_ext → CGI.", "Routing::route()"),
				s("cgi", "Lança o script", "python3 hang.py… nunca termina.", "Routing::handleCGI()"),
				s("poll", "À espera", "Os pipes não trazem nada. Os outros clientes continuam a ser atendidos.", "registerCgiFds()"),
				s("timer", "5 s", "CGI_TIMEOUT → kill(SIGKILL) + waitpid().", "checkCgiTimeouts()"),
				s("error", "504", "Gateway Timeout.", "finishCgi()"),
				s("response", "504", "Body curto em texto simples.", "HttpResponse")
			], OUT)
		},
		{
			m: "TCP", p: "cliente mudo", code: 408,
			req: "(liga-se e não envia nada)",
			res: "HTTP/1.1 408 Request Timeout\nConnection: close\nContent-Type: text/plain; charset=utf-8\nContent-Length: 19\n\n408 Request Timeout",
			steps: [
				s("client", "Liga-se… e fica calado", "Abre a ligação mas não envia nada."),
				s("poll", "accept()", "Novo fd em POLLIN. Não chega mais nada.", "acceptConnectionWithPoll()"),
				s("timer", "30 s", "CLIENT_TIMEOUT sem atividade.", "checkClientTimeouts()"),
				s("error", "408", "Request Timeout.", "sendTimeoutResponse()"),
				s("response", "408", "Com Connection: close.", "HttpResponse"),
				s("send", "Envia", "Com POLLOUT.", "sendWithPoll()"),
				s("client", "Fechada", "Depois de enviar, close(fd) e o cliente é apagado.", "closeClientFd()")
			]
		}
	];

	/* --------------------------------------------------------------- */

	var map = document.getElementById("map");
	var svg = document.getElementById("edges");
	var packet = document.getElementById("packet");
	var caption = document.getElementById("caption");
	var dots = document.getElementById("dots");
	var rawReq = document.getElementById("raw-req");
	var rawRes = document.getElementById("raw-res");
	var resBox = document.getElementById("res-box");
	var resCode = document.getElementById("res-code");
	var btnPlay = document.getElementById("btn-play");
	var nodes = {};
	var paths = {};
	var state = { scn: null, idx: -1, timer: null };
	var STEP_MS = 1500;
	var SVGNS = "http://www.w3.org/2000/svg";

	Array.prototype.forEach.call(map.querySelectorAll(".node"), function (el) {
		nodes[el.getAttribute("data-node")] = el;
	});

	function esc(str) {
		return str.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
	}

	function colorOf(el) {
		return getComputedStyle(el).getPropertyValue("--c").trim();
	}

	function renderHttp(raw) {
		var cut = raw.indexOf("\n\n");
		var head = cut < 0 ? raw : raw.slice(0, cut);
		var body = cut < 0 ? "" : raw.slice(cut + 2);
		var lines = head.split("\n");
		var html = "<span class=\"l1\">" + esc(lines[0]) + "</span>";
		if (lines.length > 1)
			html += "\n<span class=\"hd\">" + esc(lines.slice(1).join("\n")) + "</span>";
		if (cut >= 0)
			html += "\n\n<span class=\"bd\">" + esc(body) + "</span>";
		return html;
	}

	/* ------------------------- edges ------------------------- */

	function box(el) {
		var x = el.offsetLeft + el.offsetParent.offsetLeft;
		var y = el.offsetTop + el.offsetParent.offsetTop;
		var w = el.offsetWidth, h = el.offsetHeight;
		return { l: x, t: y, r: x + w, b: y + h, cx: x + w / 2, cy: y + h / 2 };
	}

	function edgePath(a, b, route, depth) {
		var y, dx;
		if (route === "over") {
			y = Math.min(a.t, b.t) - 46;
			return "M" + a.cx + "," + a.t + " C" + a.cx + "," + y + " " + b.cx + "," + y + " " + b.cx + "," + (b.t - 3);
		}
		if (route === "under") {
			y = Math.max(a.b, b.b) + depth;
			return "M" + a.cx + "," + a.b + " C" + a.cx + "," + y + " " + b.cx + "," + y + " " + b.cx + "," + (b.b + 3);
		}
		if (Math.abs(a.cx - b.cx) < 4) {
			if (b.t - a.b < 40)
				return "M" + a.cx + "," + a.b + " L" + b.cx + "," + (b.t - 3);
			return "M" + a.l + "," + a.cy + " C" + (a.l - 40) + "," + a.cy + " " + (b.l - 40) + "," + b.cy + " " + (b.l - 3) + "," + b.cy;
		}
		dx = (b.l - a.r) / 2;
		return "M" + a.r + "," + a.cy + " C" + (a.r + dx) + "," + a.cy + " " + (b.l - dx) + "," + b.cy + " " + (b.l - 3) + "," + b.cy;
	}

	function marker(id, color) {
		var m = document.createElementNS(SVGNS, "marker");
		var p = document.createElementNS(SVGNS, "path");
		m.setAttribute("id", id);
		m.setAttribute("viewBox", "0 0 10 10");
		m.setAttribute("refX", "8");
		m.setAttribute("refY", "5");
		m.setAttribute("markerWidth", "6");
		m.setAttribute("markerHeight", "6");
		m.setAttribute("orient", "auto");
		p.setAttribute("d", "M0,0 L10,5 L0,10 z");
		p.setAttribute("fill", color);
		m.appendChild(p);
		return m;
	}

	function drawEdges() {
		var defs = document.createElementNS(SVGNS, "defs");
		svg.innerHTML = "";
		defs.appendChild(marker("m-off", "#263160"));
		defs.appendChild(marker("m-on", "#e8ebf5"));
		svg.appendChild(defs);
		paths = {};
		EDGES.forEach(function (e) {
			var p = document.createElementNS(SVGNS, "path");
			p.setAttribute("d", edgePath(box(nodes[e[0]]), box(nodes[e[1]]), e[2], e[3] || 0));
			p.setAttribute("marker-end", "url(#m-off)");
			svg.appendChild(p);
			paths[e[0] + ">" + e[1]] = p;
		});
		if (state.scn && state.idx >= 0)
			go(state.idx);
	}

	/* ------------------------- player ------------------------- */

	function stop() {
		if (state.timer)
			clearInterval(state.timer);
		state.timer = null;
		btnPlay.textContent = "▶ Reproduzir";
	}

	function setEdge(key, on) {
		var p = paths[key];
		if (!p)
			return;
		p.classList.toggle("on", on);
		p.setAttribute("marker-end", on ? "url(#m-on)" : "url(#m-off)");
	}

	function movePacket(el) {
		var b = box(el);
		packet.style.opacity = "1";
		packet.style.setProperty("--pk", colorOf(el));
		packet.style.transform = "translate(" + (b.cx - 9) + "px," + (b.t - 9) + "px)";
	}

	function showResponse(visible) {
		var scn = state.scn;
		resBox.classList.toggle("hidden", !visible);
		rawRes.innerHTML = visible ? renderHttp(scn.res) : "…";
		resCode.innerHTML = visible ? "<em class=\"" + codeClass(scn.code) + "\">" + scn.code + "</em>" : "";
	}

	function codeClass(code) {
		return "s" + String(code).charAt(0);
	}

	function updateCaption(step, k, total) {
		var color = colorOf(nodes[step.n]);
		caption.style.setProperty("--cc", color);
		caption.innerHTML =
			"<span class=\"cn\">" + (k + 1) + "/" + total + "</span>" +
			"<span class=\"ct\">" + esc(step.t) + "</span>" +
			"<span class=\"cx\">" + esc(step.x) + "</span>" +
			(step.r ? "<span class=\"ref\">" + esc(step.r) + "</span>" : "");
	}

	function go(k) {
		var steps = state.scn.steps;
		state.idx = k;
		map.classList.remove("idle");
		Object.keys(nodes).forEach(function (n) { nodes[n].classList.remove("on", "now"); });
		Object.keys(paths).forEach(function (key) { setEdge(key, false); });
		for (var i = 0; i <= k; i++) {
			nodes[steps[i].n].classList.add("on");
			if (i > 0)
				setEdge(steps[i - 1].n + ">" + steps[i].n, true);
		}
		nodes[steps[k].n].classList.add("now");
		movePacket(nodes[steps[k].n]);
		updateCaption(steps[k], k, steps.length);
		Array.prototype.forEach.call(dots.children, function (d, i) {
			d.className = i < k ? "on" : (i === k ? "now" : "");
		});
		showResponse(k === steps.length - 1);
	}

	function play() {
		var last = state.scn.steps.length - 1;
		stop();
		if (state.idx >= last)
			state.idx = -1;
		btnPlay.textContent = "❚❚ Pausa";
		go(state.idx + 1);
		state.timer = setInterval(function () {
			if (state.idx >= last)
				return stop();
			go(state.idx + 1);
		}, STEP_MS);
	}

	function select(i, autoplay) {
		var scn = SCENARIOS[i];
		stop();
		state.scn = scn;
		state.idx = -1;
		Array.prototype.forEach.call(document.querySelectorAll(".scn"), function (b, j) {
			b.classList.toggle("active", i === j);
		});
		dots.innerHTML = "";
		scn.steps.forEach(function (step, k) {
			var d = document.createElement("span");
			d.title = step.t;
			d.addEventListener("click", function () { stop(); go(k); });
			dots.appendChild(d);
		});
		rawReq.innerHTML = renderHttp(scn.req);
		showResponse(false);
		if (autoplay)
			play();
		else
			idle();
	}

	function idle() {
		map.classList.add("idle");
		packet.style.opacity = "0";
		caption.style.removeProperty("--cc");
		caption.innerHTML = "<span class=\"cx\">Carrega em <b>▶ Reproduzir</b> ou escolhe outro pedido.</span>";
	}

	/* ------------------------- wiring ------------------------- */

	var bar = document.getElementById("scenarios");
	SCENARIOS.forEach(function (scn, i) {
		var b = document.createElement("button");
		b.type = "button";
		b.className = "scn";
		b.innerHTML = "<span class=\"mth " + scn.m + "\">" + scn.m + "</span>" +
			"<span>" + esc(scn.p) + "</span>" +
			"<em class=\"" + codeClass(scn.code) + "\">" + scn.code + "</em>";
		b.addEventListener("click", function () { select(i, true); });
		bar.appendChild(b);
	});

	btnPlay.addEventListener("click", function () {
		if (state.timer)
			stop();
		else
			play();
	});
	document.getElementById("btn-next").addEventListener("click", function () {
		stop();
		if (state.idx < state.scn.steps.length - 1)
			go(state.idx + 1);
	});
	document.getElementById("btn-prev").addEventListener("click", function () {
		stop();
		if (state.idx > 0)
			go(state.idx - 1);
	});

	var resizeTimer = null;
	window.addEventListener("resize", function () {
		clearTimeout(resizeTimer);
		resizeTimer = setTimeout(drawEdges, 120);
	});

	select(0, false);
	drawEdges();

	/* autoplay once when the map scrolls into view */
	if ("IntersectionObserver" in window) {
		var started = false;
		new IntersectionObserver(function (entries) {
			if (!started && entries[0].isIntersecting && state.idx < 0) {
				started = true;
				play();
			}
		}, { threshold: 0.5 }).observe(map);

		/* highlight the current section in the nav */
		var links = {};
		Array.prototype.forEach.call(document.querySelectorAll(".nav a[href^='#']"), function (a) {
			links[a.getAttribute("href").slice(1)] = a;
		});
		var spy = new IntersectionObserver(function (entries) {
			entries.forEach(function (en) {
				var link = links[en.target.id];
				if (link && en.isIntersecting) {
					Object.keys(links).forEach(function (id) { links[id].classList.remove("active"); });
					link.classList.add("active");
				}
			});
		}, { rootMargin: "-45% 0px -50% 0px" });
		Array.prototype.forEach.call(document.querySelectorAll("section[id]"), function (sec) { spy.observe(sec); });
	}
})();

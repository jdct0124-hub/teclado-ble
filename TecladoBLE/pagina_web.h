// Pagina web del teclado (se guarda en la memoria flash del ESP32)
#pragma once
#include <pgmspace.h>

const char PAGINA_HTML[] PROGMEM = R"HTMLPAG(<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no">
<title>Teclado BLE</title>
<style>
  :root{
    --fondo:#10141c; --panel:#1a2130; --tecla:#242e42; --tecla-act:#3b82f6;
    --texto:#e8ecf4; --tenue:#8b96ab; --ok:#22c55e; --mal:#ef4444; --radio:10px;
  }
  *{box-sizing:border-box; -webkit-tap-highlight-color:transparent; user-select:none;
    -webkit-user-select:none; -webkit-touch-callout:none;}
  html,body{margin:0; height:100%; overscroll-behavior:none;}
  /* Cuerpo fijo: impide que el navegador desplace o recargue la pagina al
     arrastrar el dedo (esencial para que el touchpad no recargue la pagina) */
  body{background:var(--fondo); color:var(--texto); position:fixed; inset:0; width:100%;
       font-family:system-ui,-apple-system,'Segoe UI',Roboto,sans-serif;
       display:flex; flex-direction:column; touch-action:manipulation;}

  /* Barra de estado */
  header{display:flex; align-items:center; gap:10px; padding:10px 14px; background:var(--panel);}
  header h1{font-size:1rem; margin:0; flex:1; font-weight:600;}
  .estado{display:flex; align-items:center; gap:5px; font-size:.75rem; color:var(--tenue);}
  .punto{width:9px; height:9px; border-radius:50%; background:var(--mal);}
  .punto.ok{background:var(--ok);}

  /* Pestanas */
  nav{display:flex; background:var(--panel); border-top:1px solid #0c0f16;}
  nav button{flex:1; padding:11px 0; background:none; border:none; color:var(--tenue);
             font-size:.9rem; font-weight:600; border-bottom:3px solid transparent;}
  nav button.activa{color:var(--texto); border-bottom-color:var(--tecla-act);}

  main{flex:1; overflow:auto; padding:10px; overscroll-behavior:contain;}
  .pestana{display:none;}
  .pestana.visible{display:block;}

  /* Teclado */
  #escritura{width:100%; padding:12px; font-size:1rem; border-radius:var(--radio);
             border:1px solid #2c3850; background:var(--panel); color:var(--texto); margin-bottom:10px;}
  .fila{display:flex; gap:5px; margin-bottom:5px;}
  .fila button{flex:1; min-width:0; padding:13px 0; font-size:1rem; border:none;
               border-radius:var(--radio); background:var(--tecla); color:var(--texto); font-weight:500;}
  .fila button:active{background:var(--tecla-act);}
  .fila button.ancha{flex:1.7; font-size:.75rem;}
  .fila button.fija{color:var(--tecla-act); font-size:.75rem;}
  .fila button.fija.marcada{background:var(--tecla-act); color:#fff;}
  .fila button.espacio{flex:4;}

  /* Touchpad */
  #zona-tactil{height:46vh; background:var(--panel); border-radius:var(--radio);
               border:1px dashed #33405c; display:flex; align-items:center; justify-content:center;
               color:var(--tenue); font-size:.85rem; touch-action:none; text-align:center;
               line-height:1.6; padding:8px;}
  .botones-mouse{display:flex; gap:8px; margin-top:10px;}
  .botones-mouse button{flex:1; padding:15px 0; border:none; border-radius:var(--radio);
                        background:var(--tecla); color:var(--texto); font-size:.9rem; font-weight:600;}
  .botones-mouse button:active{background:var(--tecla-act);}
  #zona-scroll{height:46vh; width:52px; background:var(--panel); border-radius:var(--radio);
               border:1px dashed #33405c; display:flex; align-items:center; justify-content:center;
               color:var(--tenue); writing-mode:vertical-rl; font-size:.75rem; touch-action:none;}
  .tactil-cont{display:flex; gap:8px;}
  .tactil-cont>div:first-child{flex:1;}

  /* Diapositivas */
  .malla{display:grid; grid-template-columns:1fr 1fr; gap:10px;}
  .malla button{padding:22px 0; border:none; border-radius:var(--radio); background:var(--tecla);
                color:var(--texto); font-size:1rem; font-weight:600;}
  .malla button:active{background:var(--tecla-act);}
  .malla button.grande{grid-column:span 1; padding:34px 0; font-size:1.4rem;}
  .malla .titulo{grid-column:span 2; color:var(--tenue); font-size:.78rem; font-weight:600;
                 text-transform:uppercase; letter-spacing:.06em; margin-top:6px;}

  /* Scripts */
  .nota-scripts{color:var(--tenue); font-size:.8rem; line-height:1.5; margin:0 0 10px;}
  #ejemplos-script{width:100%; padding:10px; border-radius:var(--radio); margin-bottom:8px;
                   background:var(--panel); color:var(--texto); border:1px solid #2c3850; font-size:.9rem;}
  #editor-script{width:100%; height:34vh; padding:12px; border-radius:var(--radio); resize:vertical;
                 background:#0c0f16; color:#c8e6a0; border:1px solid #2c3850; font-size:.9rem;
                 font-family:Consolas,'Courier New',monospace; line-height:1.5; user-select:text;
                 -webkit-user-select:text;}
  .acciones-script{display:flex; gap:8px; margin-top:8px;}
  .acciones-script button{flex:1; padding:14px 0; border:none; border-radius:var(--radio);
                          color:#fff; font-size:.95rem; font-weight:600;}
  .acciones-script .correr{background:var(--ok);}
  .acciones-script .parar{background:var(--mal);}
  .acciones-script button:disabled{opacity:.4;}
  #estado-script{margin-top:10px; padding:8px 12px; border-radius:var(--radio); background:var(--panel);
                 color:var(--tenue); font-size:.8rem; font-family:Consolas,monospace;}
  .ayuda-script{margin-top:12px; color:var(--tenue); font-size:.78rem; line-height:1.7;}
  .ayuda-script summary{cursor:pointer; font-weight:600; color:var(--texto); margin-bottom:6px;}
  .ayuda-script code{background:var(--panel); padding:1px 5px; border-radius:5px; color:#c8e6a0;}
</style>
</head>
<body>

<header>
  <h1>Teclado BLE</h1>
  <span class="estado"><span id="pto-ws" class="punto"></span>Página</span>
  <span class="estado"><span id="pto-ble" class="punto"></span>Bluetooth</span>
</header>

<nav>
  <button class="activa" data-p="teclado">⌨ Teclado</button>
  <button data-p="tactil">🖱 Touchpad</button>
  <button data-p="diapos">📽 Diapositivas</button>
  <button data-p="scripts">⚡ Scripts</button>
</nav>

<main>
  <!-- ================= TECLADO ================= -->
  <section id="teclado" class="pestana visible">
    <input id="escritura" placeholder="Escritura rápida: escribe aquí con tu teclado…" autocomplete="off">
    <div id="filas-teclado"></div>
  </section>

  <!-- ================= TOUCHPAD ================= -->
  <section id="tactil" class="pestana">
    <div class="tactil-cont">
      <div>
        <div id="zona-tactil">Desliza para mover · toque = clic<br>2 dedos = clic derecho · doble toque y mantén = arrastrar</div>
        <div class="botones-mouse">
          <button id="clic-izq">Clic izquierdo</button>
          <button id="clic-der">Clic derecho</button>
        </div>
      </div>
      <div id="zona-scroll">⇅ desplazar</div>
    </div>
  </section>

  <!-- ================= DIAPOSITIVAS ================= -->
  <section id="diapos" class="pestana">
    <div class="malla">
      <div class="titulo">Presentación</div>
      <button data-k="F5">▶ Iniciar</button>
      <button data-c="SHIFT:F5">▶ Desde actual</button>
      <button class="grande" data-k="LEFT">◀ Anterior</button>
      <button class="grande" data-k="RIGHT">Siguiente ▶</button>
      <button data-t="b">⬛ Pantalla negra</button>
      <button data-k="ESC">✕ Salir</button>
      <div class="titulo">Volumen y multimedia</div>
      <button data-k="VOL_DOWN">🔉 Vol −</button>
      <button data-k="VOL_UP">🔊 Vol +</button>
      <button data-k="MUTE">🔇 Silencio</button>
      <button data-k="PLAY">⏯ Play/Pausa</button>
    </div>
  </section>

  <!-- ================= SCRIPTS (DuckyScript) ================= -->
  <section id="scripts" class="pestana">
    <p class="nota-scripts">Automatiza secuencias de teclas en tu propio equipo (formato
       tipo DuckyScript). Úsalo solo en equipos tuyos o con permiso.</p>
    <select id="ejemplos-script">
      <option value="">— Cargar un ejemplo —</option>
      <option value="demo">Demo inofensiva (abre Bloc de notas y escribe)</option>
      <option value="buscador">Abrir buscador web</option>
      <option value="firma">Escribir una firma de correo</option>
    </select>
    <textarea id="editor-script" spellcheck="false"
      placeholder="REM Esto es un comentario&#10;DELAY 500&#10;STRING Hola mundo&#10;ENTER"></textarea>
    <div class="acciones-script">
      <button id="btn-correr" class="correr">▶ Ejecutar</button>
      <button id="btn-parar" class="parar" disabled>■ Detener</button>
    </div>
    <div id="estado-script">Listo. Escribe o carga un script y pulsa Ejecutar.</div>
    <details class="ayuda-script">
      <summary>Comandos disponibles</summary>
      <code>REM texto</code> — comentario (no hace nada)<br>
      <code>DELAY 500</code> — esperar 500 ms<br>
      <code>DEFAULTDELAY 50</code> — pausa fija entre todas las líneas<br>
      <code>STRING texto</code> — escribir texto tal cual<br>
      <code>STRINGLN texto</code> — escribir texto y pulsar Enter<br>
      <code>ENTER · TAB · SPACE · ESC · DELETE · BACKSPACE</code><br>
      <code>UP · DOWN · LEFT · RIGHT · HOME · END · PAGEUP · PAGEDOWN</code><br>
      <code>GUI r</code> — Win+R · <code>GUI</code> solo = tecla Windows<br>
      <code>CTRL c · ALT F4 · CTRL-SHIFT ESC</code> — combinaciones<br>
      <code>REPEAT 3</code> — repetir la línea anterior 3 veces
    </details>
  </section>
</main>

<script>
"use strict";
// ---------------- Conexion WebSocket ----------------
let ws = null;
const ptoWs  = document.getElementById("pto-ws");
const ptoBle = document.getElementById("pto-ble");

function conectar(){
  ws = new WebSocket("ws://" + location.hostname + ":81/");
  ws.onopen  = () => ptoWs.classList.add("ok");
  ws.onclose = () => { ptoWs.classList.remove("ok"); setTimeout(conectar, 1500); };
  ws.onmessage = ev => {
    if (ev.data === "ble:1") ptoBle.classList.add("ok");
    if (ev.data === "ble:0") ptoBle.classList.remove("ok");
  };
}
conectar();
function enviar(msg){ if (ws && ws.readyState === 1) ws.send(msg); }

// ---------------- Pestanas ----------------
document.querySelectorAll("nav button").forEach(b => {
  b.onclick = () => {
    document.querySelectorAll("nav button").forEach(x => x.classList.remove("activa"));
    document.querySelectorAll(".pestana").forEach(x => x.classList.remove("visible"));
    b.classList.add("activa");
    document.getElementById(b.dataset.p).classList.add("visible");
  };
});

// ---------------- Teclado visual ----------------
const MAYUS = {"1":"!","2":"@","3":"#","4":"$","5":"%","6":"^","7":"&","8":"*",
               "9":"(","0":")","-":"_","=":"+",",":";",".":":","/":"?","'":"\""};
const FILAS = [
  ["ESC|Esc","F1","F2","F5","F11","DELETE|Supr","HOME|Inicio","END|Fin"],
  ["1","2","3","4","5","6","7","8","9","0","-","="],
  ["q","w","e","r","t","y","u","i","o","p"],
  ["a","s","d","f","g","h","j","k","l"],
  ["MOD-SHIFT|⇧","z","x","c","v","b","n","m",",",".","BACKSPACE|⌫"],
  ["MOD-CTRL|Ctrl","MOD-ALT|Alt","WIN|Win","SPACE-espacio","'","/","ENTER|Entrar ⏎"],
  ["TAB|Tab ⇥","UP|▲","DOWN|▼","LEFT|◀","RIGHT|▶"]
];
const mods = {CTRL:false, SHIFT:false, ALT:false};
const contFilas = document.getElementById("filas-teclado");

FILAS.forEach(fila => {
  const div = document.createElement("div");
  div.className = "fila";
  fila.forEach(def => {
    const b = document.createElement("button");
    if (def.startsWith("MOD-")) {
      const [nombre, rotulo] = def.slice(4).split("|");
      b.textContent = rotulo; b.className = "fija"; b.dataset.mod = nombre;
      b.onclick = () => { mods[nombre] = !mods[nombre]; b.classList.toggle("marcada", mods[nombre]); };
    } else if (def === "SPACE-espacio") {
      b.textContent = "espacio"; b.className = "espacio";
      b.onclick = () => pulsar(" ", "SPACE");
    } else if (def.includes("|")) {
      const [nombre, rotulo] = def.split("|");
      b.textContent = rotulo; b.className = "ancha";
      b.onclick = () => pulsar(null, nombre);
    } else {
      b.textContent = def;
      b.onclick = () => pulsar(def, null);
    }
    div.appendChild(b);
  });
  contFilas.appendChild(div);
});

function modsActivos(){ return Object.keys(mods).filter(m => mods[m]); }
function limpiarMods(){
  Object.keys(mods).forEach(m => mods[m] = false);
  document.querySelectorAll("[data-mod]").forEach(b => b.classList.remove("marcada"));
}

function pulsar(caracter, especial){
  const activos = modsActivos();
  if (activos.length && !(activos.length === 1 && activos[0] === "SHIFT" && caracter)) {
    // Combinacion: CTRL/ALT (+SHIFT) + tecla
    enviar("c:" + activos.join("+") + ":" + (especial || caracter));
    limpiarMods();
    return;
  }
  if (caracter) {
    let c = caracter;
    if (mods.SHIFT) { c = MAYUS[c] || c.toUpperCase(); limpiarMods(); }
    enviar("t:" + c);
  } else if (especial) {
    enviar("k:" + especial);
  }
}

// Escritura rapida: lo tecleado con el teclado del celular se envia tal cual
const campo = document.getElementById("escritura");
let previo = "";
campo.addEventListener("input", () => {
  const actual = campo.value;
  if (actual.length < previo.length) {
    for (let i = 0; i < previo.length - actual.length; i++) enviar("k:BACKSPACE");
  } else if (actual.startsWith(previo)) {
    enviar("t:" + actual.slice(previo.length));
  }
  previo = actual;
  if (actual.length > 200) { campo.value = ""; previo = ""; }
});
campo.addEventListener("keydown", ev => {
  if (ev.key === "Enter") { enviar("k:ENTER"); campo.value = ""; previo = ""; }
});

// ---------------- Touchpad ----------------
const TIEMPO_TOQUE_MS = 250;      // toque corto = clic
const MOVIMIENTO_TOQUE_PX = 14;   // tolerancia de movimiento para un toque
const DOBLE_TOQUE_MS = 300;       // doble toque + mantener = arrastrar
const zona = document.getElementById("zona-tactil");
const punteros = new Map();       // dedos activos: pointerId -> posicion
let iniT = 0, recorrido = 0, acumX = 0, acumY = 0;
let ultimoToque = 0, arrastrando = false, huboDosDedos = false;

// Refuerzo contra gestos del navegador (recargar/desplazar/menu contextual)
function bloquearGestos(el){
  el.addEventListener("touchstart", e => e.preventDefault(), {passive:false});
  el.addEventListener("touchmove",  e => e.preventDefault(), {passive:false});
  el.addEventListener("contextmenu", e => e.preventDefault());
}
bloquearGestos(zona);

zona.addEventListener("pointerdown", ev => {
  zona.setPointerCapture(ev.pointerId);
  punteros.set(ev.pointerId, {x: ev.clientX, y: ev.clientY});
  if (punteros.size === 1) {
    iniT = Date.now(); recorrido = 0; acumX = 0; acumY = 0;
    if (Date.now() - ultimoToque < DOBLE_TOQUE_MS) { arrastrando = true; enviar("mp:l"); }
  } else {
    huboDosDedos = true;
  }
});

zona.addEventListener("pointermove", ev => {
  const p = punteros.get(ev.pointerId);
  if (!p) return;
  const dx = ev.clientX - p.x, dy = ev.clientY - p.y;
  p.x = ev.clientX; p.y = ev.clientY;
  if (punteros.size > 1) return;  // con dos dedos apoyados el cursor no se mueve
  const velocidad = Math.hypot(dx, dy);
  recorrido += velocidad;
  // Aceleracion: lento = precision, rapido = recorre toda la pantalla
  const factor = 0.9 + Math.min(velocidad / 6, 2.6);
  acumX += dx * factor; acumY += dy * factor;
  const ex = Math.round(acumX), ey = Math.round(acumY);
  if (ex || ey) { enviar("m:" + ex + ":" + ey); acumX -= ex; acumY -= ey; }
});

function finPuntero(ev){
  if (!punteros.has(ev.pointerId)) return;
  punteros.delete(ev.pointerId);
  if (punteros.size > 0) return;             // esperar a que se levanten todos
  if (arrastrando) { arrastrando = false; huboDosDedos = false; enviar("mr:l"); return; }
  const duracion = Date.now() - iniT;
  if (huboDosDedos) {
    if (duracion < 400) enviar("clk:r");     // toque con dos dedos = clic derecho
    huboDosDedos = false;
    return;
  }
  if (duracion < TIEMPO_TOQUE_MS && recorrido < MOVIMIENTO_TOQUE_PX) {
    enviar("clk:l");
    ultimoToque = Date.now();
  }
}
zona.addEventListener("pointerup", finPuntero);
zona.addEventListener("pointercancel", finPuntero);

document.getElementById("clic-izq").onclick = () => enviar("clk:l");
document.getElementById("clic-der").onclick = () => enviar("clk:r");

// Zona de desplazamiento (scroll)
const zonaScroll = document.getElementById("zona-scroll");
let scrollY = 0, scrollAcum = 0;
const PIXELES_POR_PASO = 18;
bloquearGestos(zonaScroll);
zonaScroll.addEventListener("pointerdown", ev => {
  zonaScroll.setPointerCapture(ev.pointerId);
  scrollY = ev.clientY;
});
zonaScroll.addEventListener("pointermove", ev => {
  if (ev.buttons === 0 && ev.pointerType === "mouse") return;
  scrollAcum += scrollY - ev.clientY;
  scrollY = ev.clientY;
  const pasos = Math.trunc(scrollAcum / PIXELES_POR_PASO);
  if (pasos !== 0) { enviar("s:" + pasos); scrollAcum -= pasos * PIXELES_POR_PASO; }
});

// ---------------- Diapositivas ----------------
document.querySelectorAll("#diapos button").forEach(b => {
  b.onclick = () => {
    if (b.dataset.k)      enviar("k:" + b.dataset.k);
    else if (b.dataset.c) enviar("c:" + b.dataset.c);
    else if (b.dataset.t) enviar("t:" + b.dataset.t);
  };
});

// ---------------- Scripts (intérprete tipo DuckyScript) ----------------
// Traduce cada línea del script a los comandos que ya entiende el ESP32.
// Uso responsable: solo en equipos propios o con autorización.
const EJEMPLOS = {
  demo:
    "REM Demostración inofensiva de automatización de teclas\n" +
    "DEFAULTDELAY 40\n" +
    "GUI r\n" +
    "DELAY 600\n" +
    "STRING notepad\n" +
    "ENTER\n" +
    "DELAY 1200\n" +
    "STRINGLN Hola, este texto lo escribió el ESP32 solo.\n" +
    "STRINGLN Esto demuestra la inyección de teclas (keystroke injection).",
  buscador:
    "DEFAULTDELAY 40\n" +
    "GUI r\n" +
    "DELAY 600\n" +
    "STRING https://www.google.com\n" +
    "ENTER",
  firma:
    "STRINGLN Saludos cordiales,\n" +
    "STRINGLN Tu Nombre\n" +
    "STRING tucorreo@ejemplo.com"
};

// Nombres de tecla de DuckyScript -> nombres del protocolo del ESP32
const TECLAS_DUCKY = {
  ENTER:"ENTER", RETURN:"ENTER", TAB:"TAB", SPACE:"SPACE",
  ESC:"ESC", ESCAPE:"ESC", BACKSPACE:"BACKSPACE", DELETE:"DELETE", DEL:"DELETE",
  INSERT:"INSERT", HOME:"HOME", END:"END", PAGEUP:"PGUP", PAGEDOWN:"PGDN",
  UP:"UP", UPARROW:"UP", DOWN:"DOWN", DOWNARROW:"DOWN",
  LEFT:"LEFT", LEFTARROW:"LEFT", RIGHT:"RIGHT", RIGHTARROW:"RIGHT",
  CAPSLOCK:"CAPS", WIN:"WIN", WINDOWS:"WIN", GUI:"WIN",
  F1:"F1",F2:"F2",F3:"F3",F4:"F4",F5:"F5",F6:"F6",
  F7:"F7",F8:"F8",F9:"F9",F10:"F10",F11:"F11",F12:"F12"
};
const MODIFICADORES = {CTRL:"CTRL", CONTROL:"CTRL", ALT:"ALT",
                       SHIFT:"SHIFT", GUI:"WIN", WINDOWS:"WIN", WIN:"WIN"};

const editor   = document.getElementById("editor-script");
const btnCorrer = document.getElementById("btn-correr");
const btnParar  = document.getElementById("btn-parar");
const estadoScr = document.getElementById("estado-script");
let ejecutando = false;

document.getElementById("ejemplos-script").onchange = ev => {
  if (EJEMPLOS[ev.target.value]) editor.value = EJEMPLOS[ev.target.value];
};

const esperar = ms => new Promise(r => setTimeout(r, ms));

// Convierte una línea (ya sin la palabra clave de combinación) en un comando.
function ejecutarCombinacion(partes){
  // partes = ["CTRL","SHIFT","ESC"] -> mods=[CTRL,SHIFT], tecla=ESC
  const mods = [], resto = [];
  partes.forEach(p => {
    const m = MODIFICADORES[p.toUpperCase()];
    if (m && resto.length === 0) mods.push(m); else resto.push(p);
  });
  const teclaBruta = resto.join(" ");
  if (!teclaBruta) { if (mods.length) enviar("k:" + mods[0]); return; }
  const especial = TECLAS_DUCKY[teclaBruta.toUpperCase()];
  const tecla = especial || teclaBruta;
  if (mods.length) enviar("c:" + mods.join("+") + ":" + tecla);
  else if (especial) enviar("k:" + especial);
  else enviar("t:" + teclaBruta);
}

async function correrScript(){
  if (ejecutando) return;
  if (!ws || ws.readyState !== 1) { estadoScr.textContent = "⚠ Sin conexión con el ESP32."; return; }
  ejecutando = true;
  btnCorrer.disabled = true; btnParar.disabled = false;
  const lineas = editor.value.split("\n");
  let pausaFija = 0, anterior = "";

  for (let i = 0; i < lineas.length; i++) {
    if (!ejecutando) { estadoScr.textContent = "■ Detenido en la línea " + (i + 1) + "."; break; }
    const linea = lineas[i].trim();
    estadoScr.textContent = "▶ Línea " + (i + 1) + "/" + lineas.length + ": " + (linea || "(vacía)");
    if (linea === "") { anterior = ""; continue; }

    const espacio = linea.indexOf(" ");
    const clave = (espacio < 0 ? linea : linea.slice(0, espacio)).toUpperCase();
    const arg   = espacio < 0 ? "" : linea.slice(espacio + 1);

    if (clave === "REM") { /* comentario */ }
    else if (clave === "DELAY") { await esperar(parseInt(arg) || 0); }
    else if (clave === "DEFAULTDELAY" || clave === "DEFAULT_DELAY") { pausaFija = parseInt(arg) || 0; }
    else if (clave === "STRING") { enviar("t:" + arg); }
    else if (clave === "STRINGLN") { enviar("t:" + arg); await esperar(20); enviar("k:ENTER"); }
    else if (clave === "REPEAT") {
      const veces = parseInt(arg) || 0;
      for (let r = 0; r < veces && ejecutando && anterior; r++) {
        ejecutarCombinacion(anterior.split(/\s+/));
        await esperar(pausaFija || 15);
      }
    }
    else { ejecutarCombinacion(linea.split(/\s+/)); }

    if (clave !== "DELAY" && clave !== "REM") anterior = linea;
    if (pausaFija && clave !== "DELAY") await esperar(pausaFija);
    else await esperar(8);  // ritmo mínimo para no saturar el BLE
  }

  if (ejecutando) estadoScr.textContent = "✔ Script completado (" + lineas.length + " líneas).";
  ejecutando = false;
  btnCorrer.disabled = false; btnParar.disabled = true;
}

btnCorrer.onclick = correrScript;
btnParar.onclick  = () => { ejecutando = false; };
</script>
</body>
</html>)HTMLPAG";

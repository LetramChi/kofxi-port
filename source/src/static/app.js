const $ = s => document.querySelector(s);
const API = '';
let charInfo = null;
let currentChar = null;
let currentTd = 0;
let sheetPage = 0;
const SHEET_SIZE = 50;

// --- Init ---
async function init() {
    const res = await fetch(`${API}/api/characters`);
    const chars = await res.json();
    const sel = $('#charSelect');
    for (const c of chars) {
        const opt = document.createElement('option');
        opt.value = c.hex;
        opt.textContent = `${c.name} (0x${c.hex.toUpperCase()})`;
        sel.appendChild(opt);
    }
    sel.addEventListener('change', () => loadCharacter(sel.value));
    $('#palInput').addEventListener('change', onPaletteChange);
    $('#palAuto').addEventListener('change', () => {
        $('#palInput').disabled = $('#palAuto').checked;
        onPaletteChange();
    });
    $('#scaleInput').addEventListener('change', onRefresh);
    $('#viewMode').addEventListener('change', onRefresh);

    // Keyboard navigation
    document.addEventListener('keydown', onKey);

    if (chars.length > 0) loadCharacter(chars[0].hex);
}

async function loadCharacter(hex) {
    currentChar = hex;
    currentTd = 0;
    sheetPage = 0;

    const res = await fetch(`${API}/api/character_info?char=${hex}`);
    charInfo = await res.json();

    // Update palette max
    $('#palInput').max = charInfo.num_palettes - 1;

    // Build TD list
    const list = $('#tdList');
    list.innerHTML = '';
    $('#tdHeader').textContent = `Tile Descriptors (${charInfo.num_tiles})`;

    for (const t of charInfo.tiles_summary) {
        const li = document.createElement('li');
        li.className = 'td-item';
        li.dataset.idx = t.index;
        li.innerHTML = `<span>TD ${t.index}</span><span class="dims">${t.wu*8}\u00d7${t.hu*8} refs:${t.num_refs}</span>`;
        li.addEventListener('click', () => {
            currentTd = t.index;
            updateTdSelection();
            if ($('#viewMode').value === 'single') showSingleSprite();
        });
        list.appendChild(li);
    }

    loadPalette();
    onRefresh();
}

function updateTdSelection() {
    document.querySelectorAll('.td-item').forEach(el => {
        el.classList.toggle('active', parseInt(el.dataset.idx) === currentTd);
    });
    // Scroll active into view
    const active = document.querySelector('.td-item.active');
    if (active) active.scrollIntoView({ block: 'nearest' });
}

async function loadPalette(palOverride) {
    const pal = palOverride !== undefined ? palOverride : ($('#palAuto').checked ? 0 : $('#palInput').value);
    const res = await fetch(`${API}/api/palette_preview?char=${currentChar}&pal=${pal}`);
    const data = await res.json();
    const strip = $('#palStrip');
    strip.innerHTML = '';
    if ($('#palAuto').checked && palOverride === undefined) {
        const note = document.createElement('span');
        note.style.cssText = 'font-size:11px;color:#888;font-style:italic';
        note.textContent = 'Auto (per-sprite fmt0)';
        strip.appendChild(note);
        return;
    }
    for (let i = 0; i < data.colors.length; i++) {
        const div = document.createElement('div');
        div.className = 'pal-swatch';
        div.style.background = data.colors[i] === 'transparent'
            ? 'repeating-conic-gradient(#666 0% 25%, #999 0% 50%) 50%/8px 8px'
            : data.colors[i];
        div.title = `Color ${i}: ${data.colors[i]}`;
        strip.appendChild(div);
    }
}

function onPaletteChange() {
    loadPalette();
    onRefresh();
}

function onRefresh() {
    if (!currentChar) return;
    const mode = $('#viewMode').value;
    if (mode === 'single') {
        showSingleSprite();
    } else {
        showSheet();
    }
}

function getPalParam() {
    return $('#palAuto').checked ? 'auto' : $('#palInput').value;
}

function showSingleSprite() {
    updateTdSelection();
    const pal = getPalParam();
    const scale = $('#scaleInput').value;
    const t = charInfo.tiles_summary[currentTd] || charInfo.tiles_summary[0];
    const content = $('#content');

    content.innerHTML = `
        <div class="sprite-view">
            <div class="nav-row">
                <button id="prevTd" ${currentTd <= 0 ? 'disabled' : ''}>&#9664; Prev</button>
                <span style="font-family:monospace">TD ${currentTd} / ${charInfo.num_tiles - 1}</span>
                <button id="nextTd" ${currentTd >= charInfo.num_tiles - 1 ? 'disabled' : ''}>Next &#9654;</button>
            </div>
            <div class="sprite-canvas-wrap">
                <img id="spriteImg" src="${API}/api/sprite?char=${currentChar}&td=${currentTd}&pal=${pal}&scale=${scale}"
                     alt="Sprite TD ${currentTd}">
            </div>
            <div class="sprite-info">
                <div class="field"><span class="label">Index:</span> <span class="value">${t.index}</span></div>
                <div class="field"><span class="label">Size:</span> <span class="value">${t.wu*8} \u00d7 ${t.hu*8} px</span></div>
                <div class="field"><span class="label">Grid:</span> <span class="value">${t.wu} \u00d7 ${t.hu} tiles</span></div>
                <div class="field"><span class="label">Format:</span> <span class="value">0x${t.fmt0.toString(16).padStart(2,'0')} 0x${t.fmt1.toString(16).padStart(2,'0')}</span></div>
                <div class="field"><span class="label">Palette:</span> <span class="value">${t.fmt0}</span></div>
                <div class="field"><span class="label">Refs:</span> <span class="value">${t.num_refs}</span></div>
            </div>
        </div>
    `;

    $('#prevTd').addEventListener('click', () => { if(currentTd > 0) { currentTd--; showSingleSprite(); } });
    $('#nextTd').addEventListener('click', () => { if(currentTd < charInfo.num_tiles-1) { currentTd++; showSingleSprite(); } });
}

async function showSheet() {
    const pal = getPalParam();
    const start = sheetPage * SHEET_SIZE;
    const content = $('#content');
    content.innerHTML = '<div class="loading">Loading sprites...</div>';

    const res = await fetch(`${API}/api/sprite_sheet?char=${currentChar}&pal=${pal}&start=${start}&count=${SHEET_SIZE}`);
    const data = await res.json();
    const total = data.total;
    const maxPage = Math.ceil(total / SHEET_SIZE) - 1;

    let html = `
        <div class="sprite-view">
            <div class="nav-row">
                <button id="prevPage" ${sheetPage <= 0 ? 'disabled' : ''}>&#9664; Prev Page</button>
                <span>Page ${sheetPage + 1} / ${maxPage + 1} (${total} sprites)</span>
                <button id="nextPage" ${sheetPage >= maxPage ? 'disabled' : ''}>Next Page &#9654;</button>
            </div>
            <div class="sheet-grid">
    `;

    for (const sp of data.sprites) {
        if (sp.image) {
            html += `
                <div class="sheet-cell ${sp.index === currentTd ? 'active' : ''}" data-idx="${sp.index}">
                    <img src="data:image/png;base64,${sp.image}" alt="TD ${sp.index}">
                    <div class="cell-label">TD ${sp.index} (${sp.wu*8}\u00d7${sp.hu*8})</div>
                </div>
            `;
        } else {
            html += `
                <div class="sheet-cell" data-idx="${sp.index}">
                    <div style="width:64px;height:64px;display:flex;align-items:center;justify-content:center;color:#666">\u2014</div>
                    <div class="cell-label">TD ${sp.index} (empty)</div>
                </div>
            `;
        }
    }

    html += `</div></div>`;
    content.innerHTML = html;

    // Click to select + switch to single view
    content.querySelectorAll('.sheet-cell').forEach(el => {
        el.addEventListener('click', () => {
            currentTd = parseInt(el.dataset.idx);
            updateTdSelection();
            $('#viewMode').value = 'single';
            showSingleSprite();
        });
    });

    $('#prevPage')?.addEventListener('click', () => { if(sheetPage > 0) { sheetPage--; showSheet(); } });
    $('#nextPage')?.addEventListener('click', () => { if(sheetPage < maxPage) { sheetPage++; showSheet(); } });
}

function onKey(e) {
    if (e.target.tagName === 'INPUT' || e.target.tagName === 'SELECT') return;
    const mode = $('#viewMode').value;
    if (mode === 'single') {
        if (e.key === 'ArrowLeft' && currentTd > 0) { currentTd--; showSingleSprite(); e.preventDefault(); }
        if (e.key === 'ArrowRight' && currentTd < charInfo.num_tiles-1) { currentTd++; showSingleSprite(); e.preventDefault(); }
    }
}

init();

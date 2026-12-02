const $ = s => document.querySelector(s);
const $$ = s => document.querySelectorAll(s);
const API = '';
const GAME_FPS = 60;  // KOF XI runs at 60fps; frame durations are in game ticks
let charInfo = null;
let currentChar = null;
let currentTd = 0;
let currentTab = 'sprites';
let currentSection = null;
let currentRecord = null;
let sheetPage = 0;
let framePage = 0;
const SHEET_SIZE = 50;
const FRAME_PAGE_SIZE = 20;
const HEX_PAGE = 256;
let hexOffset = 0;

// ---- Animation player state ----
let animationList = [];       // list from /api/animations
let currentAnimIdx = -1;      // selected animation index
let animFrames = [];          // loaded frames for current animation
let animFramePos = 0;         // current position within animFrames
let animPlaying = false;
let animSpeed = 1.0;
let animTimer = null;

async function init() {
    const res = await fetch(`${API}/api/characters`);
    const chars = await res.json();
    const sel = $('#charSelect');
    chars.forEach(c => {
        const opt = document.createElement('option');
        opt.value = c.hex;
        opt.textContent = `${c.name} (0x${c.hex.toUpperCase()})`;
        sel.appendChild(opt);
    });
    sel.addEventListener('change', () => loadCharacter(sel.value));
    $('#palInput').addEventListener('change', onPaletteChange);
    $('#scaleInput').addEventListener('change', onRefresh);

    $$('.tab-btn').forEach(btn => {
        btn.addEventListener('click', () => switchTab(btn.dataset.tab));
    });

    document.addEventListener('keydown', onKey);

    if (chars.length > 0) loadCharacter(chars[0].hex);
}

function switchTab(tab) {
    stopAnimPlay();
    currentTab = tab;
    $$('.tab-btn').forEach(b => b.classList.toggle('active', b.dataset.tab === tab));
    currentSection = null;
    currentRecord = null;
    hexOffset = 0;
    sheetPage = 0;
    framePage = 0;
    // Restore sidebar if hidden
    const sidebar = $('#sidebar');
    if (sidebar) sidebar.style.display = '';
    const main = document.querySelector('main');
    if (main) main.style.gridTemplateColumns = '';
    buildSidebar();
    onRefresh();
}

async function loadCharacter(charHex) {
    currentChar = charHex;
    currentTd = 0;
    currentSection = null;
    currentRecord = null;
    sheetPage = 0;
    framePage = 0;
    hexOffset = 0;
    animationList = [];
    currentAnimIdx = -1;
    v2Data = null;
    currentActionAct = -1;
    v2ActionFrames = [];
    animFrames = [];
    animFramePos = 0;
    stopAnimPlay();

    const res = await fetch(`${API}/api/character_info?char=${charHex}`);
    charInfo = await res.json();

    $('#modBadge').style.display = charInfo.modified ? '' : 'none';
    buildSidebar();
    onRefresh();
    loadPalette();
}

function buildSidebar() {
    const sb = $('#sidebar');
    if (!charInfo) { sb.innerHTML = ''; return; }

    if (currentTab === 'sprites') {
        let html = `<h3>Tile Descriptors (${charInfo.num_tiles})</h3>
            <div class="nav-row" style="margin:4px 0;gap:4px">
                <select id="viewMode" style="font-size:11px;background:#0a0a1a;color:#ddd;border:1px solid #444;border-radius:3px;padding:2px 4px">
                    <option value="single">Single Sprite</option>
                    <option value="sheet">Sprite Sheet</option>
                </select>
            </div>
            <div id="palPreview" class="palette-strip"></div>
            <ul class="td-list">`;
        const maxShow = Math.min(charInfo.num_tiles, 500);
        for (let i = 0; i < maxShow; i++) {
            const t = charInfo.tiles_summary[i];
            html += `<li class="td-item ${i===currentTd?'active':''}" data-idx="${i}">
                <span>TD ${i}</span>
                <span class="dims">${t.wu*8}×${t.hu*8}</span>
            </li>`;
        }
        if (charInfo.num_tiles > maxShow) html += `<li style="color:#666;padding:4px">... ${charInfo.num_tiles - maxShow} more</li>`;
        html += `</ul>`;
        sb.innerHTML = html;

        sb.querySelectorAll('.td-item').forEach(el => {
            el.addEventListener('click', () => {
                currentTd = parseInt(el.dataset.idx);
                updateTdSelection();
                const vm = $('#viewMode');
                if (vm) vm.value = 'single';
                showSingleSprite();
            });
        });

        const vm = $('#viewMode');
        if (vm) vm.addEventListener('change', () => {
            if (vm.value === 'single') showSingleSprite();
            else { sheetPage = Math.floor(currentTd / SHEET_SIZE); showSheet(); }
        });

    } else if (currentTab === 'sections') {
        const secs = Object.entries(charInfo.sections).sort((a,b)=>parseInt(a[0])-parseInt(b[0]));
        let html = `<h3>UNI Sections (${secs.length})</h3>
            <div style="margin:4px 0">
                <button class="btn btn-warning" style="font-size:11px;width:100%;margin-bottom:4px" onclick="downloadUni()">⬇ Download UNI</button>
                <button class="btn btn-secondary" style="font-size:11px;width:100%" onclick="resetChanges()">↺ Reset Changes</button>
            </div>`;
        for (const [sidStr, info] of secs) {
            const sid = parseInt(sidStr);
            html += `<div class="sec-item ${currentSection===sid?'active':''}" data-sid="${sid}">
                <span>${sid}: ${info.name}</span>
                <span class="sec-size">${formatSize(info.size)}</span>
            </div>`;
        }
        sb.innerHTML = html;

        sb.querySelectorAll('.sec-item').forEach(el => {
            el.addEventListener('click', () => {
                currentSection = parseInt(el.dataset.sid);
                currentRecord = null;
                hexOffset = 0;
                buildSidebar();
                showSectionDetail();
            });
        });

    } else if (currentTab === 'frames') {
        let html = `<h3>Animation Frames</h3>
            <p style="color:#888;font-size:11px;padding:4px">Total: ${charInfo.num_frames} frames</p>
            <div class="frame-goto-row">
                <label style="font-size:10px;color:#888">Go to frame_id:</label>
                <input type="number" id="gotoFrame" min="0" max="${charInfo.num_frames - 1}" value="${framePage * FRAME_PAGE_SIZE}" style="width:60px;font-size:11px;background:#0a0a1a;color:#ddd;border:1px solid #444;border-radius:3px;padding:2px 4px;font-family:monospace">
                <button class="btn btn-secondary" id="gotoFrameBtn" style="font-size:10px;padding:3px 8px">Go</button>
            </div>`;
        // Action filter dropdown
        if (v2Data && v2Data.actions.length > 0) {
            html += `<div style="margin:6px 0">
                <label style="font-size:10px;color:#888">Filter by action:</label>
                <select id="frameActionFilter" style="width:100%;font-size:10px;background:#0a0a1a;color:#ddd;border:1px solid #444;border-radius:3px;padding:2px 4px;margin-top:2px">
                    <option value="">— All frames —</option>`;
            for (const a of v2Data.actions) {
                const name = a.name || '';
                html += `<option value="${a.act}">act ${a.act} ${name} (${a.n_frames}f)</option>`;
            }
            html += `</select></div>`;
        }
        html += `<div id="palPreview" class="palette-strip"></div>`;
        sb.innerHTML = html;
        const gotoBtn = sb.querySelector('#gotoFrameBtn');
        const gotoInput = sb.querySelector('#gotoFrame');
        if (gotoBtn && gotoInput) {
            const doGoto = () => {
                const target = parseInt(gotoInput.value);
                if (!isNaN(target) && target >= 0 && target < charInfo.num_frames) {
                    framePage = Math.floor(target / FRAME_PAGE_SIZE);
                    showFrames();
                }
            };
            gotoBtn.addEventListener('click', doGoto);
            gotoInput.addEventListener('keydown', e => { if (e.key === 'Enter') doGoto(); });
            // Store doGoto on the element for programmatic access
            gotoBtn._doGoto = doGoto;
        }
        const filterSel = sb.querySelector('#frameActionFilter');
        if (filterSel) {
            filterSel.addEventListener('change', () => {
                const act = parseInt(filterSel.value);
                if (!isNaN(act)) {
                    loadActionFramesForEdit(act);
                } else {
                    framePage = 0; showFrames();
                }
            });
        }

    } else if (currentTab === 'animations') {
        let html = `<h3>Actions</h3>
            <p style="color:#888;font-size:11px;padding:4px">${v2Data ? v2Data.actions.length : '?'} actions</p>`;
        if (v2Data && v2Data.actions.length > 0) {
            for (const a of v2Data.actions) {
                const active = a.act === currentActionAct;
                const fd = a.startup_ticks !== undefined
                    ? `S:${a.startup_ticks}A:${a.active_formula}R:${a.recovery_ticks}`
                    : '';
                html += `<div class="anim-item ${active ? 'active' : ''}" data-act="${a.act}">
                    <span class="anim-item-label">act ${a.act} <span style="color:#9fe89f;font-size:10px">${a.name || ''}</span></span>
                    <span class="anim-item-count" style="color:#ffd479;font-size:10px">${fd}</span>
                </div>`;
            }
        } else if (!v2Data) {
            html += `<p style="color:#666;font-size:11px;padding:4px">Loading...</p>`;
        }
        sb.innerHTML = html;
        sb.querySelectorAll('.anim-item').forEach(el => {
            el.addEventListener('click', () => selectAction(parseInt(el.dataset.act)));
        });
    }
}

function updateTdSelection() {
    $$('.td-item').forEach(el => {
        el.classList.toggle('active', parseInt(el.dataset.idx) === currentTd);
    });
    // Scroll active into view
    const active = document.querySelector('.td-item.active');
    if (active) active.scrollIntoView({ block: 'nearest' });
}

async function loadPalette() {
    const pal = $('#palInput').value;
    const res = await fetch(`${API}/api/palette_preview?char=${currentChar}&pal=${pal}`);
    const data = await res.json();
    const strip = $('#palPreview');
    if (!strip) return;
    strip.innerHTML = data.colors.map(c =>
        `<div class="pal-swatch" style="background:${c === 'transparent' ? '#000' : c}" title="${c}"></div>`
    ).join('');
}

function onPaletteChange() { loadPalette(); onRefresh(); }

function onRefresh() {
    if (!charInfo) return;
    if (currentTab === 'sprites') {
        const vm = $('#viewMode');
        if (vm && vm.value === 'sheet') showSheet();
        else showSingleSprite();
    } else if (currentTab === 'frames') {
        showFrames();
    } else if (currentTab === 'animations') {
        if (currentActionAct >= 0 && animFrames.length) showAnimPlayer();
        else showAnimationsTab();
    } else if (currentTab === 'runtime_anims') {
        showRuntimeAnimationsTab();
    } else if (currentTab === 'sections') {
        if (currentSection !== null) showSectionDetail();
        else showSectionsOverview();
    }
}

async function showSingleSprite() {
    if (!charInfo) return;
    updateTdSelection();
    const pal = $('#palInput').value;
    const scale = $('#scaleInput').value;
    const td = charInfo.tiles_summary[currentTd];

    const content = $('#content');
    content.innerHTML = `
        <div class="sprite-view">
            <div class="nav-row">
                <button id="prevTd" class="btn btn-secondary" ${currentTd<=0?'disabled':''}>◀ Prev</button>
                <span style="font-size:13px">TD ${currentTd} / ${charInfo.num_tiles - 1}</span>
                <button id="nextTd" class="btn btn-secondary" ${currentTd>=charInfo.num_tiles-1?'disabled':''}>Next ▶</button>
            </div>
            <div class="sprite-canvas-wrap">
                <img src="${API}/api/sprite?char=${currentChar}&td=${currentTd}&pal=${pal}&scale=${scale}" alt="TD ${currentTd}">
            </div>
            <div class="sprite-info">
                <div class="field"><span class="label">Size:</span><span class="value">${td.wu*8}×${td.hu*8} px</span></div>
                <div class="field"><span class="label">Units:</span><span class="value">${td.wu}×${td.hu}</span></div>
                <div class="field"><span class="label">Format:</span><span class="value">0x${td.fmt0.toString(16).padStart(2,'0')} / 0x${td.fmt1.toString(16).padStart(2,'0')}</span></div>
                <div class="field"><span class="label">Refs:</span><span class="value">${td.num_refs} tiles</span></div>
            </div>
        </div>`;

    $('#prevTd')?.addEventListener('click', () => { if(currentTd>0){currentTd--;showSingleSprite();} });
    $('#nextTd')?.addEventListener('click', () => { if(currentTd<charInfo.num_tiles-1){currentTd++;showSingleSprite();} });

    status(`TD ${currentTd}: ${td.wu*8}×${td.hu*8}px, format 0x${td.fmt0.toString(16).padStart(2,'0')}, ${td.num_refs} tile refs`);
}

async function showSheet() {
    const pal = $('#palInput').value;
    const start = sheetPage * SHEET_SIZE;
    const content = $('#content');
    content.innerHTML = '<div class="loading">Loading sprite sheet...</div>';

    const res = await fetch(`${API}/api/sprite_sheet?char=${currentChar}&pal=${pal}&start=${start}&count=${SHEET_SIZE}`);
    const data = await res.json();
    const total = data.total;
    const maxPage = Math.max(0, Math.ceil(total / SHEET_SIZE) - 1);

    let html = `<div class="nav-row" style="margin-bottom:8px">
        <button id="prevPage" class="btn btn-secondary" ${sheetPage<=0?'disabled':''}>◀ Prev</button>
        <span style="font-size:12px">Page ${sheetPage+1}/${maxPage+1} (${total} sprites)</span>
        <button id="nextPage" class="btn btn-secondary" ${sheetPage>=maxPage?'disabled':''}>Next ▶</button>
    </div><div class="sheet-grid">`;

    for (const sp of data.sprites) {
        if (sp.image) {
            html += `<div class="sheet-cell ${sp.index===currentTd?'active':''}" data-idx="${sp.index}">
                <img src="data:image/png;base64,${sp.image}" alt="TD ${sp.index}">
                <div class="cell-label">TD ${sp.index}</div>
            </div>`;
        } else {
            html += `<div class="sheet-cell" data-idx="${sp.index}">
                <div style="width:48px;height:48px;display:flex;align-items:center;justify-content:center;color:#666">—</div>
                <div class="cell-label">TD ${sp.index}</div>
            </div>`;
        }
    }
    html += `</div></div>`;
    content.innerHTML = html;

    content.querySelectorAll('.sheet-cell').forEach(el => {
        el.addEventListener('click', () => {
            currentTd = parseInt(el.dataset.idx);
            updateTdSelection();
            const vm = $('#viewMode');
            if(vm) vm.value = 'single';
            showSingleSprite();
        });
    });

    $('#prevPage')?.addEventListener('click', () => { if(sheetPage>0){sheetPage--;showSheet();} });
    $('#nextPage')?.addEventListener('click', () => { if(sheetPage<maxPage){sheetPage++;showSheet();} });
}

// ---- Animations Tab (v2 model) ----

let v2Data = null;
let currentActionAct = -1;
let v2ActionFrames = [];

async function showAnimationsTab() {
    const content = $('#content');
    if (!v2Data) {
        content.innerHTML = '<div class="loading">Loading v2 animation model...</div>';
        const res = await fetch(`${API}/api/v2/animations?char=${currentChar}`);
        v2Data = await res.json();
        buildSidebar();
    }
    if (!v2Data || !v2Data.actions.length) {
        content.innerHTML = '<div class="loading">No actions found.</div>';
        return;
    }
    const actions = v2Data.actions;
    let html = `<div class="section-detail">
        <div class="section-header">
            <h2>Actions — ${charInfo.name} (v2 model)</h2>
            <div class="desc">${actions.length} actions. S=startup A=active R=recovery (total ticks).</div>
        </div>
        <table class="record-table">
            <tr><th>Act</th><th>Name</th><th>Frame Data</th><th>Anims</th><th>Frames</th><th>Category</th></tr>`;
    for (const a of actions) {
        const name = a.name || '';
        const fd = a.startup_ticks !== undefined
            ? `S:${a.startup_ticks} A:${a.active_formula} R:${a.recovery_ticks} (${a.total_ticks}T)`
            : `⚔${a.active_ticks}t`;
        html += `<tr class="record-row" data-act="${a.act}" style="cursor:pointer">
            <td class="rec-idx"><b>${a.act}</b></td>
            <td style="color:#9fe89f;font-weight:600">${name || '?'}</td>
            <td style="color:#ffd479;font-size:11px">${fd}</td>
            <td class="rec-sz">[${a.anim_ids.join(',')}]</td>
            <td class="rec-sz">${a.n_frames}f</td>
            <td style="font-size:10px;color:#888">${a.label}</td>
        </tr>`;
    }
    html += `</table></div>`;
    content.innerHTML = html;
    content.querySelectorAll('.record-row').forEach(el => {
        el.addEventListener('click', () => selectAction(parseInt(el.dataset.act)));
    });
    status(`${actions.length} actions loaded (v2 model)`);
}

async function selectAction(actNum) {
    currentActionAct = actNum;
    v2ActionFrames = [];
    stopAnimPlay();
    buildSidebar();

    const content = $('#content');
    content.innerHTML = '<div class="loading">Loading action frames...</div>';

    const action = v2Data.actions.find(a => a.act === actNum);
    if (!action) { content.innerHTML = '<div class="error">Action not found</div>'; return; }

    const researchChar = currentChar;
    const researchPromise = fetch(`${API}/api/mapped_info?char=${encodeURIComponent(researchChar)}&action=${actNum}`)
        .then(res => res.ok ? res.json() : null).catch(() => null);
    const pal = $('#palInput').value;
    let allFrames = [];
    for (const aid of action.anim_ids) {
        try {
            const res = await fetch(`${API}/api/v2/anim_frames?char=${currentChar}&anim=${aid}&pal=${pal}`);
            const data = await res.json();
            data.frames.forEach(f => { f._anim = aid; });
            allFrames = allFrames.concat(data.frames);
        } catch (e) { console.warn('anim', aid, e); }
    }

    // Slot-based hitbox inheritance
    const N_SLOTS = 7;
    const slotBoxes = new Array(N_SLOTS).fill(null);
    for (const f of allFrames) {
        const defBySlot = {};
        for (const h of f.hitboxes) defBySlot[h.slot] = h;
        f._effective = []; f._definedSlots = []; f._inheritedSlots = [];
        let active = f.hitbox_active !== undefined ? f.hitbox_active : 0;
        const defined = f.hitbox_mask !== undefined ? f.hitbox_mask : 0;
        if (!active && defined) active = defined;
        for (let s = 0; s < N_SLOTS; s++) {
            if (!(active & (1 << s)) && !(defined & (1 << s))) continue;
            if (defined & (1 << s)) {
                const h = defBySlot[s];
                if (h) { slotBoxes[s] = h; f._effective.push({...h, _inherited: false, _slot: s}); f._definedSlots.push(s); }
            } else {
                if (slotBoxes[s]) { f._effective.push({...slotBoxes[s], _inherited: true, _slot: s}); f._inheritedSlots.push(s); }
            }
        }
    }

    // Compute phases
    let phase = "startup", activeParts = [], curPhase = [];
    const sumTicks = arr => arr.length ? arr.reduce((s,f)=>s+f.duration,0) : 0;
    v2ActionFrames._startup = 0; v2ActionFrames._active = "0"; v2ActionFrames._recovery = 0;
    for (const f of allFrames) {
        const hasAtk = f._effective.some(h => h.box_type === "attack" || h._slot === 4);
        if (hasAtk) {
            if (phase === "startup") { v2ActionFrames._startup = sumTicks(curPhase); curPhase = []; }
            if (phase === "gap") { activeParts.push("[" + sumTicks(curPhase) + "]"); curPhase = []; }
            phase = "active"; curPhase.push(f);
        } else {
            if (phase === "active") { activeParts.push(String(sumTicks(curPhase))); curPhase = []; phase = "gap"; }
            if (phase === "startup" || phase === "gap") curPhase.push(f);
        }
        f._phase = phase;
    }
    if (phase === "active") activeParts.push(String(sumTicks(curPhase)));
    else v2ActionFrames._recovery = sumTicks(curPhase);
    v2ActionFrames._active = activeParts.length ? activeParts.join(",") : "0";

    const research = await researchPromise;
    if (currentChar !== researchChar || currentActionAct !== actNum) return;
    allFrames._research = research;
    v2ActionFrames = allFrames;
    animFrames = allFrames;
    animFramePos = 0;
    showAnimPlayer();
}

function mappedActionHtml(research) {
    if (!research || !research.available) return '';
    const native = research.native_uni_reads || {};
    const observations = native.observations || [];
    const traceCount = new Set(observations.map(row => row.trace_sha256 || native.trace_sha256)).size;
    const commands = ((research.script || {}).commands || []).filter(command => command.consumer_semantics);
    const controlled = research.action.controlled_runtime_observations;
    const contactRows = (research.combat_contact || []).filter(row => row.action_ids.includes(Number(research.action.action_id)));
    const contactHtml = contactRows.map(row => {
        const fields = new Map();
        for (const item of row.parameter_sources) {
            const key = `${item.field_index}:${item.section_offset}:${item.value}:${item.caller_return}`;
            fields.set(key, item);
        }
        const values = [...fields.values()].map(item =>
            `<li>Sec3 record ${item.record_index}, field 0x${item.field_index.toString(16).padStart(2,'0')} = ${item.value}, offset 0x${item.section_offset.toString(16)}, reader return 0x${item.caller_return.toString(16)}</li>`
        ).join('');
        const effects = row.effect_accumulations.map(item =>
            `<li>Accumulated ${escapeHtml(item.field)} ${item.delta} at 0x${item.pc.toString(16)}</li>`
        ).join('');
        const pairs = row.accepted_pairs.map(pair => `<li>Frame ${pair.fight_frame}: box owners ${pair.boxes.map(box =>
            `character ${box.owner ? box.owner.char_selector : 'unknown'}, slot ${box.owner ? box.owner.slot : 'unknown'}`).join(' vs ')}</li>`).join('');
        return `<p>Sec3 reads observed in this contact capture (binary <code>${escapeHtml(row.binary_sha256.slice(0,12))}</code>):</p><ul>${values}</ul>${effects ? `<p>Effect accumulators:</p><ul>${effects}</ul>` : ''}${pairs ? `<p>Accepted collision pairs:</p><ul>${pairs}</ul>` : ''}<p>Other actions and defenders remain unconfirmed.</p>`;
    }).join('');
    const counterHtml = controlled ? `<p>Controlled capture: ${escapeHtml(controlled.scope)}.</p><ul>${controlled.trials.map(trial =>
        `<li>${escapeHtml(trial.outcome)}: health −${trial.counters.health.decrease}, stun −${trial.counters.stun.decrease}, guard −${trial.counters.guard.decrease}</li>`
    ).join('')}</ul><p>Counter deltas apply to the listed captures.</p>` : '';
    const rows = commands.map(command => {
        const semantics = command.consumer_semantics;
        return `<li><code>${escapeHtml(command.opcode_hex)}</code> · ${escapeHtml(semantics.name)}
            <ul>${semantics.effects.map(effect => `<li>${escapeHtml(effect)}</li>`).join('')}</ul></li>`;
    }).join('');
    return `<details style="margin:8px 0;font-size:11px;color:#aaa">
        <summary>UNI evidence · Sec4 entry ${research.action.sec4_entry} · ${traceCount} captures for this action</summary>
        <p>${observations.length} read correlations. Reads during an action do not by themselves prove collision or damage.</p>
        ${counterHtml}
        ${contactHtml}
        ${rows ? `<p>Verified script consumers; execution of each command requires trace evidence.</p><ul>${rows}</ul>` : ''}
    </details>`;
}

function showAnimPlayer() {
    if (!animFrames.length) return;
    const fr = animFrames[animFramePos];
    const total = animFrames.length;
    const action = v2Data ? v2Data.actions.find(a => a.act === currentActionAct) : null;
    const name = action ? (action.name || `act ${action.act}`) : 'Animation';

    // Timeline bar
    let tlHtml = '';
    for (let i = 0; i < animFrames.length; i++) {
        const f = animFrames[i];
        const hasAtk = f._effective && f._effective.some(h => h.box_type === "attack" || h._slot === 4);
        const cls = i === animFramePos ? 'anim-tl-frame active' : (hasAtk ? 'anim-tl-frame hit' : 'anim-tl-frame');
        tlHtml += `<div class="${cls}" data-pos="${i}" title="fid ${f.frame_id} · ${f.duration}t${hasAtk?' · ATK':''}"></div>`;
    }

    // Sprites (with scale support)
    let spritesHtml = '';
    const scale = parseInt($('#scaleInput')?.value) || 1;
    if (fr.sprite && fr.sprite.image) {
        const w = fr.sprite.wu ? fr.sprite.wu * 8 * scale : 'auto';
        spritesHtml += `<div class="frame-sprite-cell" title="TD ${fr.sprite.td_index}">
            <img src="data:image/png;base64,${fr.sprite.image}" alt="TD ${fr.sprite.td_index}"
                 style="image-rendering:pixelated;width:${w}px">
            <div class="frame-sprite-label">TD ${fr.sprite.td_index} (${scale}×)</div>
        </div>`;
    }

    // Hitboxes with slot info
    let hbHtml = '';
    const effective = fr._effective || fr.hitboxes || [];
    for (const hb of effective) {
        const inh = hb._inherited ? ' ⇢' : '';
        const sl = hb._slot !== undefined ? ` [s${hb._slot}]` : '';
        hbHtml += `<div class="hitbox-row" data-boxtype="${hb.box_type}">
            <span class="hitbox-type-badge" data-boxtype="${hb.box_type}">${hb.box_type}${sl}${inh}</span>
            <span style="color:#888;font-size:10px">0x${hb.box_id.toString(16)} pos=(${hb.x_center*2},${hb.y_center*2}) ${hb.half_w*2}×${hb.half_h*2}</span>
        </div>`;
    }

    const fdInfo = v2ActionFrames._startup !== undefined
        ? `<div style="color:#ffd479;font-size:12px;margin-bottom:4px">S:${v2ActionFrames._startup} A:${v2ActionFrames._active} R:${v2ActionFrames._recovery} (${v2ActionFrames._startup + v2ActionFrames._recovery + (v2ActionFrames._active.split(',').reduce((s,p)=>s+(parseInt(p.replace(/[\[\]]/g,''))||0),0))}T)</div>`
        : '';

    const phaseColor = fr._phase === 'active' ? '#e05555' : fr._phase === 'startup' ? '#888' : fr._phase === 'gap' ? '#c0a050' : '#7a9ac0';
    const ms = (fr.duration * 1000 / 60).toFixed(0);

    const content = $('#content');
    content.innerHTML = `<div class="section-detail">
        <div class="section-header">
            <h2>${name}${action ? ' — act ' + action.act : ''}</h2>
            <div class="anim-player-meta">
                <span class="frame-badge" style="background:#16213e;color:#aaa">${total} frames</span>
                <span class="frame-badge" style="background:#16213e;color:#8be9fd">fid ${fr.frame_id}</span>
                <span class="frame-badge" style="background:#16213e;color:#aaa">${fr.duration}t (~${ms}ms)</span>
                <span class="frame-badge" style="background:${phaseColor}22;color:${phaseColor};border:1px solid ${phaseColor}44">${fr._phase || '?'}</span>
                <button class="btn btn-secondary" style="font-size:11px;padding:3px 8px" id="animEditFrame" title="Jump to this frame in the Frames tab for editing">✎ Edit Frame</button>
                <button class="btn btn-secondary" id="animBackToList" style="font-size:11px;padding:3px 8px;margin-left:8px">← All Actions</button>
            </div>
            ${fdInfo}
            ${mappedActionHtml(v2ActionFrames._research)}
            <div class="anim-player-timeline" id="animTimeline">${tlHtml}</div>
        </div>
        <div class="anim-controls">
            <button class="btn btn-secondary" id="animFirst">⏮</button>
            <button class="btn btn-secondary" id="animPrev">◀</button>
            <button class="btn btn-success" id="animPlayPause">${animPlaying ? '⏸ Pause' : '▶ Play'}</button>
            <button class="btn btn-secondary" id="animNext">▶</button>
            <button class="btn btn-secondary" id="animLast">⏭</button>
            <span class="anim-frame-counter">Frame <b>${animFramePos + 1}</b> / ${total}</span>
            <span style="color:#888;font-size:11px">Speed:</span>
            ${[0.25,0.5,1,2,4].map(s => `<button class="btn ${animSpeed===s?'btn-warning':'btn-secondary'} anim-speed-btn" data-speed="${s}" style="font-size:11px;padding:3px 6px">${s}×</button>`).join('')}
        </div>
        <div class="frame-sprites" style="padding:8px">${spritesHtml || '<div style="color:#666;font-size:11px">No sprite</div>'}</div>
        <div class="hitbox-section">
            <div class="hitbox-section-title">Hitboxes (${effective.length})</div>
            ${hbHtml || '<div style="color:#666;font-size:11px;padding:4px">None</div>'}
        </div>
        <div style="font-size:10px;color:#888;padding:4px">flags=0x${fr.flags.toString(16)} mask=0x${(fr.hitbox_mask||0).toString(16)} active=0x${(fr.hitbox_active||0).toString(16)} vel=${fr.velocity||0}</div>
    </div>`;

    // Bind controls
    content.querySelector('#animBackToList')?.addEventListener('click', () => {
        stopAnimPlay(); currentActionAct = -1; v2ActionFrames = []; buildSidebar(); showAnimationsTab();
    });
    content.querySelector('#animFirst')?.addEventListener('click', () => { animFramePos = 0; stopAnimPlay(); showAnimPlayer(); });
    content.querySelector('#animPrev')?.addEventListener('click', () => { if (animFramePos > 0) { animFramePos--; stopAnimPlay(); showAnimPlayer(); } });
    content.querySelector('#animNext')?.addEventListener('click', () => { if (animFramePos < total - 1) { animFramePos++; stopAnimPlay(); showAnimPlayer(); } });
    content.querySelector('#animLast')?.addEventListener('click', () => { animFramePos = total - 1; stopAnimPlay(); showAnimPlayer(); });
    content.querySelector('#animPlayPause')?.addEventListener('click', () => {
        if (animPlaying) stopAnimPlay(); else startAnimPlay();
        showAnimPlayer();
    });
    content.querySelectorAll('.anim-speed-btn').forEach(btn => {
        btn.addEventListener('click', () => {
            animSpeed = parseFloat(btn.dataset.speed);
            if (animPlaying) { stopAnimPlay(); startAnimPlay(); }
            showAnimPlayer();
        });
    });
    content.querySelectorAll('.anim-tl-frame').forEach(el => {
        el.addEventListener('click', () => { stopAnimPlay(); animFramePos = parseInt(el.dataset.pos); showAnimPlayer(); });
    });

    // Edit Frame → jump to Frames tab at this frame index
    content.querySelector('#animEditFrame')?.addEventListener('click', () => {
        stopAnimPlay();
        const fid = animFramePos;
        // Restore sidebar before switching
        const sidebar = $('#sidebar');
        if (sidebar) sidebar.style.display = '';
        const main = document.querySelector('main');
        if (main) main.style.gridTemplateColumns = '';
        switchTab('frames');
        setTimeout(() => {
            framePage = Math.floor(fid / FRAME_PAGE_SIZE);
            showFrames();
        }, 150);
    });

    if (animPlaying) scheduleNextFrame();
    status(`${name}: frame ${animFramePos + 1}/${total} · fid ${fr.frame_id} · ${fr.duration}t · ${fr._phase || '?'}`);
}

// ---- Animation playback ----

function startAnimPlay() {
    if (animPlaying) return;
    animPlaying = true;
    scheduleNextFrame();
}

function stopAnimPlay() {
    animPlaying = false;
    if (animTimer) { clearTimeout(animTimer); animTimer = null; }
}

function scheduleNextFrame() {
    if (!animPlaying || !animFrames.length) return;
    const fr = animFrames[animFramePos];
    const frameMs = (fr.duration / GAME_FPS / animSpeed) * 1000;
    animTimer = setTimeout(() => {
        if (!animPlaying) return;
        animFramePos = (animFramePos + 1) % animFrames.length;
        showAnimPlayer();
    }, Math.max(16, frameMs));
}

// ---- Action-filtered frame editing ----
async function loadActionFramesForEdit(actNum) {
    const content = $('#content');
    content.innerHTML = '<div class="loading">Loading action frames for editing...</div>';

    // Hide sidebar for more editing space
    const sidebar = $('#sidebar');
    if (sidebar) sidebar.style.display = 'none';
    const main = document.querySelector('main');
    if (main) main.style.gridTemplateColumns = '1fr';

    if (!v2Data) {
        const res = await fetch(`${API}/api/v2/animations?char=${currentChar}`);
        v2Data = await res.json();
    }
    const action = v2Data.actions.find(a => a.act === actNum);
    if (!action) { content.innerHTML = '<div class="error">Action not found</div>'; return; }

    const pal = $('#palInput').value;
    let allFrames = [];
    for (const aid of action.anim_ids) {
        const res = await fetch(`${API}/api/v2/anim_frames?char=${currentChar}&anim=${aid}&pal=${pal}`);
        const data = await res.json();
        data.frames.forEach(f => { f._anim = aid; });
        allFrames = allFrames.concat(data.frames);
    }

    // Apply slot-based inheritance
    const N_SLOTS = 7;
    const slotBoxes = new Array(N_SLOTS).fill(null);
    for (const f of allFrames) {
        const defBySlot = {};
        for (const h of f.hitboxes) defBySlot[h.slot] = h;
        f._effective = [];
        let active = f.hitbox_active !== undefined ? f.hitbox_active : 0;
        const defined = f.hitbox_mask !== undefined ? f.hitbox_mask : 0;
        if (!active && defined) active = defined;
        for (let s = 0; s < N_SLOTS; s++) {
            if (!(active & (1 << s)) && !(defined & (1 << s))) continue;
            if (defined & (1 << s)) {
                const h = defBySlot[s];
                if (h) { slotBoxes[s] = h; f._effective.push({...h, _inherited: false, _slot: s}); }
            } else {
                if (slotBoxes[s]) f._effective.push({...slotBoxes[s], _inherited: true, _slot: s});
            }
        }
    }

    const name = action.name || `act ${action.act}`;
    // Audit: count vp and box_id values across all frames
    const vpCounts = {}, idCounts = {};
    for (const f of allFrames) {
        for (const hb of (f._effective || f.hitboxes)) {
            if (hb._inherited) continue;
            const vp = hb.visual_param || 0;
            const id = hb.box_id;
            vpCounts[vp] = (vpCounts[vp] || 0) + 1;
            idCounts[id] = (idCounts[id] || 0) + 1;
        }
    }
    const BOXTYPE_LABELS = {0:"dummy",1:"vulnerable",2:"vulnerable",3:"counterVuln",4:"counterVuln",5:"vulnerable",6:"counterVuln",7:"vulnerable",
        0x1C:"guard",0x1D:"guard",0x1E:"guard",0x80:"clash",0x81:"clash",0x82:"clash",0x83:"clash"};
    const auditVp = Object.entries(vpCounts).sort((a,b)=>b[1]-a[1]).map(([vp,c])=>`vp=${vp}(${c}×)`).join(' ');
    const auditId = Object.entries(idCounts).sort((a,b)=>b[1]-a[1]).map(([id,c]) => {
        const idn = parseInt(id);
        const lbl = idn >= 0x20 && idn <= 0x7F ? 'atk' : idn >= 0x0F && idn <= 0x1B ? 'projVuln' : BOXTYPE_LABELS[idn] || '';
        return `0x${idn.toString(16)}${lbl?'='+lbl:''}(${c}×)`;
    }).join(' ');

    let html = `<div class="section-detail">
        <div class="section-header">
            <h2>${name} — act ${action.act}</h2>
            <div class="desc">${allFrames.length} frames. S:${action.startup_ticks||0} A:${action.active_formula||0} R:${action.recovery_ticks||0} (${action.total_ticks||0}T)
            <br><span style="font-size:10px;color:#888">Fields: <b>vp</b>=visual_param(render hint) <b>id</b>=box_id(0x01=vuln 0x20+=atk 0x1C=guard 0x80=clash) <b>yc</b>=Y×2 <b>xc</b>=X(signed) <b>hh</b>=half-height <b>hw</b>=half-width</span>
            <br><span style="font-size:9px;color:#666">AUDIT — vp: ${auditVp || 'none'} | box_id: ${auditId || 'none'}</span>
            </div>
        </div>`;

    for (const f of allFrames) {
        const sp = f.sprite;
        let spriteHtml = '';
        if (sp && sp.image) {
            spriteHtml = `<img src="data:image/png;base64,${sp.image}" style="image-rendering:pixelated;max-width:100px;max-height:100px;border:1px solid #333" title="TD ${sp.td_index}">`;
        }

        let hbHtml = '';
        const eff = f._effective || f.hitboxes;
        for (const hb of eff) {
            const inh = hb._inherited ? ' ⇢' : '';
            const sl = hb._slot !== undefined ? ` [s${hb._slot}]` : '';
            hbHtml += `<div class="hitbox-row" data-boxtype="${hb.box_type}">
                <span class="hitbox-type-badge" data-boxtype="${hb.box_type}">${hb.box_type}${sl}${inh}</span>
                <span style="color:#888;font-size:10px">0x${hb.box_id.toString(16)} (${hb.half_w*2}×${hb.half_h*2}) @ (${hb.x_center*2},${hb.y_center*2})</span>`;
            // Edit fields only for non-inherited boxes
            if (!hb._inherited && f.offset) {
                hbHtml += `<div class="hitbox-edit-row" style="margin-top:2px;font-size:9px">
                    vp:<input type="number" value="${hb.visual_param||63}" style="width:28px" data-offset="${f.offset}" data-slot="${hb._slot||hb.slot}" data-field="vp" title="visual_param (render hint)">
                    id:<input type="text" value="0x${hb.box_id.toString(16).padStart(2,'0')}" style="width:28px" data-offset="${f.offset}" data-slot="${hb._slot||hb.slot}" data-field="box_id" title="box_id (interaction type)">
                    yc:<input type="number" value="${hb.y_center}" style="width:28px" data-offset="${f.offset}" data-slot="${hb._slot||hb.slot}" data-field="yc" title="y_center (position Y = yc×2)">
                    xc:<input type="number" value="${hb.x_center}" style="width:32px" data-offset="${f.offset}" data-slot="${hb._slot||hb.slot}" data-field="xc" title="x_center (signed horizontal offset)">
                    hh:<input type="number" value="${hb.half_h}" style="width:28px" data-offset="${f.offset}" data-slot="${hb._slot||hb.slot}" data-field="hh" title="half-height (collision height = hh×2)">
                    hw:<input type="number" value="${hb.half_w}" style="width:28px" data-offset="${f.offset}" data-slot="${hb._slot||hb.slot}" data-field="hw" title="half-width (collision width = hw×2)">
                    <button class="btn btn-secondary hb-save-btn" style="font-size:9px;padding:1px 4px" data-offset="${f.offset}" data-slot="${hb._slot||hb.slot}">Save</button>
                </div>`;
            }
            hbHtml += `</div>`;
        }

        html += `<div class="frame-card" style="margin:4px 0;width:100%">
            <div class="frame-header-row">
                <div class="frame-meta">
                    <span class="frame-title">fid ${f.frame_id}</span>
                    <span class="frame-badge frame-badge-duration">${f.duration}t</span>
                    <span class="frame-badge" style="background:#16213e;color:#8be9fd">fl:0x${f.flags.toString(16)}</span>
                    <span class="frame-badge" style="background:#16213e;color:#aaa">mask:0x${(f.hitbox_mask||0).toString(16)} active:0x${(f.hitbox_active||0).toString(16)}</span>
                    ${f.velocity !== null ? `<span class="frame-badge" style="background:#16213e;color:#f1fa8c">vel:${f.velocity}</span>` : ''}
                </div>
            </div>
            <div class="frame-body" style="flex-direction:row;align-items:flex-start;gap:12px">
                <div class="frame-sprites" style="min-width:120px">${spriteHtml || '<span style="color:#555">—</span>'}</div>
                <div class="hitbox-section" style="flex:1">
                    ${hbHtml || '<div style="color:#666;font-size:10px">No hitboxes</div>'}
                </div>
            </div>`;
        // Add slot buttons for unused slots below defined ones
        const defSlots = (f._effective || []).filter(h => !h._inherited).map(h => h._slot !== undefined ? h._slot : h.slot);
        const maxDefSlot = defSlots.length ? Math.max(...defSlots) : -1;
        const availableSlots = [];
        for (let s = 0; s <= Math.min(maxDefSlot + 2, 6); s++) {
            if (!defSlots.includes(s) && !(f.hitbox_mask && (f.hitbox_mask & (1 << s)))) {
                availableSlots.push(s);
            }
        }
        if (availableSlots.length) {
            html += `<div style="font-size:9px;color:#888;padding:2px 8px">+slot: `;
            for (const s of availableSlots.slice(0, 4)) {
                html += `<button class="btn btn-secondary add-slot-btn" data-offset="${f.offset}" data-slot="${s}" style="font-size:9px;padding:1px 4px;margin:1px" title="Add hitbox to slot ${s}">s${s}</button>`;
            }
            html += `</div>`;
        }
        html += `</div>`;
    }
    html += `</div>`;
    content.innerHTML = html;

    // Add Slot buttons
    content.querySelectorAll('.add-slot-btn').forEach(btn => {
        btn.addEventListener('click', async () => {
            const off = parseInt(btn.dataset.offset);
            const slot = parseInt(btn.dataset.slot);
            btn.textContent = '...';
            btn.disabled = true;
            try {
                const res = await fetch(`${API}/api/add_hitbox`, {
                    method: 'POST',
                    headers: {'Content-Type': 'application/json'},
                    body: JSON.stringify({char: currentChar, frame_offset: off, slot: slot}),
                });
                const r = await res.json();
                if (r.ok) { loadActionFramesForEdit(actNum); }
                else { alert('Error: ' + (r.error || 'unknown')); btn.textContent = 's'+slot; btn.disabled = false; }
            } catch (e) { alert('Error: ' + e.message); btn.textContent = 's'+slot; btn.disabled = false; }
        });
    });

    // Save buttons
    content.querySelectorAll('.hb-save-btn').forEach(btn => {
        btn.addEventListener('click', async () => {
            const off = parseInt(btn.dataset.offset);
            const slot = parseInt(btn.dataset.slot);
            const row = btn.closest('.hitbox-edit-row');
            const getVal = (field) => {
                const inp = row.querySelector(`[data-field="${field}"]`);
                if (!inp) return null;
                const v = inp.value;
                if (field === 'box_id') {
                    const parsed = parseInt(v, 16);
                    return isNaN(parsed) ? null : parsed;
                }
                const n = parseInt(v);
                return isNaN(n) ? null : n;
            };
            const payload = {
                char: currentChar,
                frame_offset: off,
                slot: slot,
                vp: getVal('vp'),
                box_id: getVal('box_id'),
                yc: getVal('yc'),
                xc: getVal('xc'),
                hh: getVal('hh'),
                hw: getVal('hw'),
            };
            btn.textContent = '...';
            btn.disabled = true;
            try {
                const res = await fetch(`${API}/api/update_hitbox_v2`, {
                    method: 'POST',
                    headers: {'Content-Type': 'application/json'},
                    body: JSON.stringify(payload),
                });
                const r = await res.json();
                btn.textContent = r.ok ? '✓' : '✗';
                if (r.ok) loadActionFramesForEdit(actNum);
                setTimeout(() => { btn.textContent = 'Save'; btn.disabled = false; }, 800);
            } catch (e) { alert('Error: ' + e.message); btn.textContent = 'Save'; btn.disabled = false; }
        });
    });

    status(`${name}: ${allFrames.length} frames loaded for editing`);
}

// ---- Frames View ----

/**
 * PS2 Action Category mapping — from runtime analysis (player+0x204h).
 * Maps state_type (byte 2 of frame header) to a human-readable label.
 * Based on cross-referencing PS2 memlog capture data.
 */
const STATE_TYPE_MAP = {
    0: {label: 'Idle', color: '#50fa7b', group: 'movement'},
    1: {label: 'Walk Back', color: '#50fa7b', group: 'movement'},
    2: {label: 'Walk Fwd', color: '#50fa7b', group: 'movement'},
    3: {label: 'Jumping', color: '#8be9fd', group: 'movement'},
    4: {label: 'Crouch/Jump Startup', color: '#8be9fd', group: 'movement'},
    5: {label: 'Landing', color: '#50fa7b', group: 'movement'},
    13: {label: 'Super Attack', color: '#ffb86c', group: 'super'},
    32: {label: 'Atk Startup', color: '#ff5555', group: 'attack'},
    33: {label: 'Atk Active', color: '#ff5555', group: 'attack'},
    35: {label: 'Atk Recovery', color: '#ff5555', group: 'attack'},
    53: {label: 'Special A/C', color: '#bd93f9', group: 'special'},
    57: {label: 'Cinematic', color: '#ff79c6', group: 'super'},
    73: {label: 'Special B', color: '#bd93f9', group: 'special'},
    75: {label: 'Special D', color: '#bd93f9', group: 'special'},
    120: {label: 'Tag Super', color: '#ff79c6', group: 'super'},
    122: {label: 'EX/Super', color: '#ffb86c', group: 'super'},
    255: {label: 'Multi-phase', color: '#f1fa8c', group: 'special'},
};

function getStateInfo(stateType) {
    if (STATE_TYPE_MAP[stateType]) return STATE_TYPE_MAP[stateType];
    if (stateType <= 5) return {label: 'Move ' + stateType, color: '#50fa7b', group: 'movement'};
    if (stateType >= 32 && stateType <= 35) return {label: 'Attack ' + stateType, color: '#ff5555', group: 'attack'};
    if (stateType >= 50 && stateType < 80) return {label: 'Special ' + stateType, color: '#bd93f9', group: 'special'};
    if (stateType >= 120) return {label: 'Super ' + stateType, color: '#ffb86c', group: 'super'};
    return {label: 'State ' + stateType, color: '#888', group: 'other'};
}

function getFlagsDesc(flags) {
    const parts = [];
    if (flags & 0x80) parts.push('END');
    if (flags & 0x40) parts.push('SPECIAL');
    if (flags & 0x20) parts.push('NORMAL');
    return parts.length ? parts.join('+') : 'NONE';
}

async function showFrames() {
    // Restore sidebar if it was hidden by action filter editing
    const sidebar = $('#sidebar');
    if (sidebar && sidebar.style.display === 'none') {
        sidebar.style.display = '';
        const main = document.querySelector('main');
        if (main) main.style.gridTemplateColumns = '';
        buildSidebar();
    }
    const pal = $('#palInput').value;
    const start = framePage * FRAME_PAGE_SIZE;
    const content = $('#content');
    content.innerHTML = '<div class="loading">Loading animation frames...</div>';

    const res = await fetch(`${API}/api/frames?char=${currentChar}&pal=${pal}&start=${start}&count=${FRAME_PAGE_SIZE}`);
    const data = await res.json();
    const total = data.total;
    const maxPage = Math.max(0, Math.ceil(total / FRAME_PAGE_SIZE) - 1);

    let html = `<div class="section-detail">
        <div class="section-header">
            <h2>Animation Frames — ${charInfo.name}</h2>
            <div class="desc">
                Each frame defines one animation step: sprite tiles, duration, hitboxes, and state category.
                <br>State types correlate with PS2 runtime <code>actionCategory</code> at <code>player+0x204h</code>.
                Duration (byte 0) is in game ticks (~60fps). The animation system ticks ~1 anim frame per ~5 game frames (variable).
                <br><b>Byte 2</b> (state_type) maps to PS2 action categories: 0-5=movement, 32-35=attacks, 53/73/75=specials, 122+=supers.
            </div>
        </div>
        <div class="nav-row" style="margin:8px 0">
            <button id="prevFramePage" class="btn btn-secondary" ${framePage<=0?'disabled':''}>◀ Prev</button>
            <span style="font-size:12px">Page ${framePage+1}/${maxPage+1} (${total} frames)</span>
            <button id="nextFramePage" class="btn btn-secondary" ${framePage>=maxPage?'disabled':''}>Next ▶</button>
        </div>`;

    for (const fr of data.frames) {
        const stInfo = getStateInfo(fr.state_type !== undefined ? fr.state_type : fr.type);
        const flagsDesc = fr.flags_desc || getFlagsDesc(fr.flags);
        const dur = fr.duration !== undefined ? fr.duration : fr.type;
        const hbFlagsHex = fr.hitbox_flags !== undefined ? fr.hitbox_flags.toString(16).padStart(2,'0') : '??';
        const endClass = fr.is_end_frame ? ' frame-card-end' : '';
        const sprIdx = fr.sprite_idx !== undefined ? fr.sprite_idx : '?';
        html += `<div class="frame-card${endClass}">
            <div class="frame-header-row">
                <div class="frame-meta">
                    <span class="frame-title">Frame ${fr.index}</span>
                    <span class="frame-badge frame-badge-duration" title="Duration in game ticks (~60fps)">${dur} tick${dur !== 1 ? 's' : ''}</span>
                    <span class="frame-badge" style="background:${stInfo.color}22;color:${stInfo.color};border:1px solid ${stInfo.color}44" title="State type (byte 2) = ${fr.state_type !== undefined ? fr.state_type : '?'} — PS2 actionCategory">${stInfo.label}</span>
                    <span class="frame-badge" style="background:#16213e;color:#8be9fd" title="Flags byte: ${flagsDesc}">flags: 0x${fr.flags.toString(16).padStart(2,'0')} (${flagsDesc})</span>
                    <span class="hitbox-flags-badge" title="Active hitbox bitmask">hb: 0x${hbFlagsHex}</span>
                    <span class="frame-badge" style="background:#16213e;color:#aaa" title="Sprite grid dimensions">grid: ${fr.grid_w}×${fr.grid_h}</span>
                    <span class="frame-badge" style="background:#16213e;color:#aaa" title="Frame data size">${fr.size}B</span>
                    <span class="frame-badge" style="background:#16213e;color:#50fa7b" title="Sprite layer count">${fr.td_indices.length} sprites</span>
                    <span class="frame-badge" style="background:#16213e;color:#f1fa8c" title="Sprite sequence index (byte 16) — correlates with PS2 animFrameIndex">seq: ${sprIdx}</span>
                </div>
            </div>
            <div class="frame-body">
                <div class="frame-sprites">`;

        if (fr.sprites.length > 0) {
            for (const sp of fr.sprites) {
                if (sp.image) {
                    html += `<div class="frame-sprite-cell" title="TD ${sp.td_index} (${sp.wu*8}×${sp.hu*8}px)">
                        <img src="data:image/png;base64,${sp.image}" alt="TD ${sp.td_index}">
                        <div class="frame-sprite-label">TD ${sp.td_index}</div>
                    </div>`;
                } else {
                    html += `<div class="frame-sprite-cell" title="TD ${sp.td_index}">
                        <div style="width:48px;height:48px;display:flex;align-items:center;justify-content:center;color:#666">—</div>
                        <div class="frame-sprite-label">TD ${sp.td_index}</div>
                    </div>`;
                }
            }
        } else {
            html += `<div style="color:#666;font-size:11px;padding:8px">No sprite references</div>`;
        }

        html += `</div>
                <div class="frame-hex-data">
                    <div class="frame-hex-label">Header (32 bytes):</div>
                    <div class="frame-hex-content">${fr.header_hex}</div>
                    <div class="frame-header-fields">
                        <span title="Byte 0: Duration">dur:<b>${dur}</b></span>
                        <span title="Byte 1: Flags">fl:<b>0x${fr.flags.toString(16).padStart(2,'0')}</b></span>
                        <span title="Byte 2: State type (PS2 actionCategory)">st:<b>${fr.state_type !== undefined ? fr.state_type : '?'}</b></span>
                        <span title="Byte 7: Hitbox flags">hb:<b>0x${hbFlagsHex}</b></span>
                        <span title="Bytes 12-13: Tile ref (u16 LE)">tRef:<b>${fr.tile_ref !== undefined ? fr.tile_ref : '?'}</b></span>
                        <span title="Byte 16: Sprite sequence index">sIdx:<b>${sprIdx}</b></span>
                        <span title="Byte 17: Sprite bank">bank:<b>0x${(fr.sprite_bank !== undefined ? fr.sprite_bank : 0).toString(16).padStart(2,'0')}</b></span>
                        <span title="Sub-entries count">subs:<b>${fr.num_sub_entries !== undefined ? fr.num_sub_entries : fr.td_indices.length}</b></span>
                    </div>
                    <div class="frame-td-list">TD refs: [${fr.td_indices.slice(0, 30).join(', ')}${fr.td_indices.length > 30 ? ', … (' + fr.td_indices.length + ' total)' : ''}]</div>
                </div>
            </div>`;

        // Hitbox viewer + editor
        html += `<div class="hitbox-section">
            <div class="hitbox-section-title">Hitbox Rectangles</div>`;

        if (fr.hitboxes && fr.hitboxes.length > 0) {
            // Composite canvas showing sprite + hitboxes together
            const compositeId = `hb-composite-${fr.index}`;
            html += `<div class="hitbox-composite-wrap">
                <canvas id="${compositeId}" class="hitbox-composite-canvas" width="220" height="220"></canvas>
                <div style="color:#666;font-size:9px;text-align:center;margin-top:2px">Sprite + hitboxes</div>
            </div>`;

            fr.hitboxes.forEach((hb, hbi) => {
                const canvasId = `hb-canvas-${fr.index}-${hbi}`;
                const collW = hb.collision_width !== undefined ? hb.collision_width : hb.eff_width;
                const collH = hb.collision_height !== undefined ? hb.collision_height : hb.eff_height;
                const yC = hb.y_center !== undefined ? hb.y_center : '?';
                const xC = hb.x_center !== undefined ? hb.x_center : '?';
                const slotLabel = hb.slot !== undefined ? ` [s${hb.slot}]` : '';
                html += `<div class="hitbox-row" data-boxtype="${hb.box_type}">
                    <div class="hitbox-canvas-wrap">
                        <canvas id="${canvasId}" class="hitbox-canvas" width="80" height="80"></canvas>
                    </div>
                    <div class="hitbox-info">
                        <div>
                            <span class="hitbox-type-badge" data-boxtype="${hb.box_type}">${hb.box_type}${slotLabel}</span>
                            <span style="color:#666;font-size:10px">ID: 0x${hb.box_id.toString(16).padStart(2,'0')}</span>
                        </div>
                        <div class="hitbox-dims">
                            Collision: <b>${collW}×${collH}</b>px
                            (half: ${hb.collision_half_h !== undefined ? hb.collision_half_h : hb.extra1}×${hb.collision_half_w !== undefined ? hb.collision_half_w : hb.extra2})
                        </div>
                        <div style="color:#888;font-size:10px">
                            Y center: <b>${yC}</b> (pos.y=${typeof yC === 'number' ? yC*2 : '?'})
                            &nbsp; X center: <b>${xC >= 0 ? '+' : ''}${xC}</b>
                            &nbsp; Visual: ${hb.half_width}
                        </div>
                        <div class="hitbox-edit-row" data-frame="${fr.index}" data-hbidx="${hbi}">
                            <div class="hitbox-edit-field"><label>W/2:</label><input type="number" class="hb-edit-hw" value="${hb.half_width}" min="0" max="255"></div>
                            <div class="hitbox-edit-field"><label>H/2:</label><input type="number" class="hb-edit-hh" value="${hb.half_height}" min="0" max="255"></div>
                            <div class="hitbox-edit-field"><label>Y:</label><input type="number" class="hb-edit-yo" value="${hb.y_offset}" min="-128" max="127"></div>
                            <div class="hitbox-edit-field"><label>ID:</label><input type="text" class="hb-edit-id" value="0x${hb.box_id.toString(16).padStart(2,'0')}" style="width:40px"></div>
                            <button class="hitbox-save-btn" data-frame="${fr.index}" data-hbidx="${hbi}" data-offset="${fr.offset}">Save</button>
                        </div>
                    </div>
                </div>`;
            });
        } else {
            html += `<div class="hitbox-no-data">No hitbox data for this frame</div>`;
        }
        html += `</div></div>`;
    }

    html += `</div>`;
    content.innerHTML = html;

    // Draw hitbox canvases
    for (const fr of data.frames) {
        if (!fr.hitboxes) continue;
        fr.hitboxes.forEach((hb, hbi) => {
            drawHitboxCanvas(`hb-canvas-${fr.index}-${hbi}`, hb);
        });
        // Draw composite canvas with sprite + hitboxes (async sprite load)
        if (fr.hitboxes.length > 0) {
            if (fr.sprites && fr.sprites.length > 0 && fr.sprites[0].image) {
                const spriteImg = new Image();
                spriteImg.onload = () => drawCompositeHitboxCanvas(`hb-composite-${fr.index}`, fr.hitboxes, spriteImg);
                spriteImg.onerror = () => drawCompositeHitboxCanvas(`hb-composite-${fr.index}`, fr.hitboxes, null);
                spriteImg.src = 'data:image/png;base64,' + fr.sprites[0].image;
            } else {
                drawCompositeHitboxCanvas(`hb-composite-${fr.index}`, fr.hitboxes, null);
            }
        }
    }

    // Hitbox save buttons
    content.querySelectorAll('.hitbox-save-btn').forEach(btn => {
        btn.addEventListener('click', async () => {
            const frameIdx = parseInt(btn.dataset.frame);
            const hbIdx = parseInt(btn.dataset.hbidx);
            const frameOffset = parseInt(btn.dataset.offset);
            const row = btn.closest('.hitbox-edit-row');
            const hw = parseInt(row.querySelector('.hb-edit-hw').value);
            const hh = parseInt(row.querySelector('.hb-edit-hh').value);
            const yo = parseInt(row.querySelector('.hb-edit-yo').value);
            const idStr = (row.querySelector('.hb-edit-id').value || '').trim();
            const bid = parseInt(idStr, idStr.startsWith('0x') ? 16 : 10);

            const invalid = [];
            if (isNaN(hw)) invalid.push('W/2');
            if (isNaN(hh)) invalid.push('H/2');
            if (isNaN(yo)) invalid.push('Y');
            if (isNaN(bid)) invalid.push('ID');
            if (invalid.length > 0) {
                status(`✗ Invalid value for: ${invalid.join(', ')}`);
                return;
            }
            if (hw < 0 || hw > 255 || hh < 0 || hh > 255 || bid < 0 || bid > 255) {
                status('✗ W/2, H/2, ID must be 0-255');
                return;
            }
            if (yo < -128 || yo > 127) {
                status('✗ Y offset must be -128..127');
                return;
            }

            btn.disabled = true;
            btn.textContent = '...';
            try {
                const res = await fetch(`${API}/api/update_hitbox`, {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify({
                        char: currentChar,
                        frame_index: frameIdx,
                        hitbox_index: hbIdx,
                        half_width: hw,
                        half_height: hh,
                        y_offset: yo,
                        box_id: bid,
                    }),
                });
                const result = await res.json();
                if (result.ok) {
                    status(`✓ Hitbox ${hbIdx} of frame ${frameIdx} updated`);
                    $('#modBadge').style.display = '';
                    charInfo.modified = true;
                    showFrames();
                } else {
                    status(`✗ Error: ${result.error}`);
                }
            } catch (e) {
                status(`✗ Error: ${e.message}`);
            } finally {
                btn.disabled = false;
                btn.textContent = 'Save';
            }
        });
    });

    // Sprite click → jump to sprites tab
    content.querySelectorAll('.frame-sprite-cell').forEach(el => {
        el.addEventListener('click', () => {
            const title = el.getAttribute('title') || '';
            const m = title.match(/TD (\d+)/);
            if (m) {
                currentTd = parseInt(m[1]);
                switchTab('sprites');
                const vm = $('#viewMode');
                if (vm) vm.value = 'single';
                showSingleSprite();
            }
        });
    });

    $('#prevFramePage')?.addEventListener('click', () => { if(framePage>0){framePage--;showFrames();} });
    $('#nextFramePage')?.addEventListener('click', () => { if(framePage<maxPage){framePage++;showFrames();} });

    status(`Animation Frames: showing ${data.frames.length} of ${total} frames`);
}

// ---- Hitbox canvas drawing ----
const HITBOX_COLORS = {
    vulnerable:  { fill: 'rgba(85,136,224,0.25)',  stroke: '#5588e0' },
    attack:      { fill: 'rgba(224,85,85,0.25)',   stroke: '#e05555' },
    guard:       { fill: 'rgba(78,204,208,0.25)',  stroke: '#4eccd0' },
    counterVuln: { fill: 'rgba(127,168,255,0.25)', stroke: '#7fa8ff' },
    projVuln:    { fill: 'rgba(85,192,112,0.25)',  stroke: '#55c070' },
    projAttack:  { fill: 'rgba(220,220,20,0.25)',  stroke: '#dcdc14' },
    clash:       { fill: 'rgba(153,153,153,0.25)', stroke: '#999999' },
    throw:       { fill: 'rgba(208,85,208,0.25)',  stroke: '#d055d0' },
    collision:   { fill: 'rgba(138,192,64,0.25)',  stroke: '#8ac040' },
    unused:      { fill: 'rgba(74,74,74,0.25)',    stroke: '#4a4a4a' },
    dummy:       { fill: 'rgba(100,100,100,0.10)', stroke: '#555' },
};

function drawHitboxCanvas(canvasId, hb) {
    const canvas = document.getElementById(canvasId);
    if (!canvas) return;
    const ctx = canvas.getContext('2d');
    const cw = canvas.width, ch = canvas.height;

    ctx.clearRect(0, 0, cw, ch);

    // Draw crosshair at center (player origin = feet)
    const cx = cw / 2, cy = ch * 0.85;
    ctx.strokeStyle = '#444';
    ctx.lineWidth = 1;
    ctx.setLineDash([2, 2]);
    ctx.beginPath();
    ctx.moveTo(cx, 0); ctx.lineTo(cx, ch);
    ctx.moveTo(0, cy); ctx.lineTo(cw, cy);
    ctx.stroke();
    ctx.setLineDash([]);

    // Use corrected collision dimensions (confirmed via PS2 runtime)
    const collW = (hb.collision_width !== undefined) ? hb.collision_width : hb.eff_width;
    const collH = (hb.collision_height !== undefined) ? hb.collision_height : hb.eff_height;
    const yCenter = (hb.y_center !== undefined) ? hb.y_center : 0;
    const xCenter = (hb.x_center !== undefined) ? hb.x_center : 0;

    if (collW === 0 && collH === 0) return;

    // Scale to fit: max possible dimension is 255*2=510
    const maxExtent = Math.max(collW, yCenter * 2 + collH, 1);
    const scale = Math.min((cw - 10) / (maxExtent * 1.2), (ch - 10) / (maxExtent * 1.2), 1);

    const w = collW * scale;
    const h = collH * scale;
    const posY = yCenter * 2 * scale;  // position.y = y_center * 2
    const posX = xCenter * 2 * scale;  // position.x ≈ x_center * 2

    // Box center: origin at feet (cx, cy), Y positive = up
    const boxCenterX = cx + posX;
    const boxCenterY = cy - posY;
    const rx = boxCenterX - w / 2;
    const ry = boxCenterY - h / 2;

    const colors = HITBOX_COLORS[hb.box_type] || HITBOX_COLORS.dummy;
    ctx.fillStyle = colors.fill;
    ctx.fillRect(rx, ry, w, h);
    ctx.strokeStyle = colors.stroke;
    ctx.lineWidth = 2;
    ctx.strokeRect(rx, ry, w, h);

    // Draw small origin dot (player feet)
    ctx.fillStyle = '#e94560';
    ctx.beginPath();
    ctx.arc(cx, cy, 2, 0, Math.PI * 2);
    ctx.fill();

    // Label with box_type and optional slot
    ctx.fillStyle = colors.stroke;
    ctx.font = '9px monospace';
    const lbl = hb.slot !== undefined
        ? `${hb.box_type} [s${hb.slot}]`
        : hb.box_type;
    ctx.fillText(lbl, rx + 2, ry - 3);
}

/**
 * Draw a composite canvas showing all hitboxes of a frame together,
 * positioned correctly relative to the player origin.
 */
function drawCompositeHitboxCanvas(canvasId, hitboxes, spriteImg) {
    const canvas = document.getElementById(canvasId);
    if (!canvas) return;
    const ctx = canvas.getContext('2d');
    const cw = canvas.width, ch = canvas.height;

    ctx.clearRect(0, 0, cw, ch);

    // Origin at feet (matching /anims convention)
    const ox = cw / 2, oy = ch - 40;

    // Compute zoom: fit sprite + all hitboxes in canvas
    let maxExtent = 80; // minimum extent (rough character height)
    if (spriteImg && spriteImg.complete && spriteImg.naturalWidth) {
        maxExtent = Math.max(maxExtent, spriteImg.naturalWidth, spriteImg.naturalHeight);
    }
    for (const hb of hitboxes) {
        const collW = (hb.collision_width !== undefined) ? hb.collision_width : hb.eff_width;
        const collH = (hb.collision_height !== undefined) ? hb.collision_height : hb.eff_height;
        const yCenter = (hb.y_center !== undefined) ? hb.y_center : 0;
        const xCenter = (hb.x_center !== undefined) ? hb.x_center : 0;
        maxExtent = Math.max(maxExtent, collW, yCenter * 2 + collH, Math.abs(xCenter) * 2 + collW);
    }
    const zoom = Math.min((cw - 20) / (maxExtent * 1.15), (oy - 10) / (maxExtent * 1.15), 3);

    // Ground line + center crosshair
    ctx.strokeStyle = '#3a4150'; ctx.lineWidth = 1;
    ctx.setLineDash([2, 4]);
    ctx.beginPath();
    ctx.moveTo(0, oy); ctx.lineTo(cw, oy);
    ctx.moveTo(ox, 0); ctx.lineTo(ox, ch);
    ctx.stroke();
    ctx.setLineDash([]);

    // Draw sprite (centered, feet at origin)
    if (spriteImg && spriteImg.complete && spriteImg.naturalWidth) {
        const sw = spriteImg.naturalWidth * zoom;
        const sh = spriteImg.naturalHeight * zoom;
        ctx.globalAlpha = 0.6;
        ctx.imageSmoothingEnabled = false;
        ctx.drawImage(spriteImg, ox - sw / 2, oy - sh, sw, sh);
        ctx.globalAlpha = 1;
    }

    // Draw hitboxes using SAME zoom
    for (const hb of hitboxes) {
        const collW = (hb.collision_width !== undefined) ? hb.collision_width : hb.eff_width;
        const collH = (hb.collision_height !== undefined) ? hb.collision_height : hb.eff_height;
        const yCenter = (hb.y_center !== undefined) ? hb.y_center : 0;
        const xCenter = (hb.x_center !== undefined) ? hb.x_center : 0;
        if (collW === 0 && collH === 0) continue;

        // Position: same coordinate system as /anims
        const cx = ox + xCenter * 2 * zoom;
        const cy = oy - yCenter * 2 * zoom;
        const w = collW * zoom;
        const h = collH * zoom;
        const rx = cx - w / 2;
        const ry = cy - h / 2;

        const colors = HITBOX_COLORS[hb.box_type] || HITBOX_COLORS.dummy;
        ctx.fillStyle = colors.fill;
        ctx.fillRect(rx, ry, w, h);
        ctx.strokeStyle = colors.stroke;
        ctx.lineWidth = 1.5;
        ctx.strokeRect(rx, ry, w, h);

        // Label
        ctx.fillStyle = colors.stroke;
        ctx.font = '7px monospace';
        const lbl = hb.slot !== undefined ? `s${hb.slot}` : '';
        ctx.fillText(lbl, rx + 1, ry - 2);
    }

    // Origin dot
    ctx.fillStyle = '#e94560';
    ctx.beginPath();
    ctx.arc(ox, oy, 2, 0, Math.PI * 2);
    ctx.fill();
}

// ---- Section Views ----
function showSectionsOverview() {
    const content = $('#content');
    const secs = Object.entries(charInfo.sections).sort((a,b)=>parseInt(a[0])-parseInt(b[0]));
    const mapped = charInfo.mapped;
    let mappedHtml = '';
    if (mapped && mapped.available) {
        const c = mapped.character || {};
        const cov = mapped.coverage || {};
        const route = mapped.combat_damage_route || {};
        const sec18 = mapped.sec18_runtime || {};
        const receiverSource = route.receiver_descriptor_source || {};
        const observedReceivers = receiverSource.runtime_observed_links || [];
        const damageObs = receiverSource.receiver_damage_observations || {};
        mappedHtml = `<div style="margin:10px 0;padding:8px;border:1px solid #39405c;border-radius:4px;background:#11162a">
            <strong>Research mapping</strong>
            <span style="color:#50fa7b;margin-left:8px">${c.name || 'indexed character'}</span>
            <div style="color:#aaa;font-size:11px;margin-top:4px">
                ${mapped.source || ''} · ${mapped.sections.length} mapped sections ·
                Sec. 21: ${cov.section_21_status || 'unknown'}
            </div>
            <div style="color:#aaa;font-size:11px;margin-top:3px">
                Damage route: ${route.status || 'unavailable'} · confidence ${route.confidence || 'unknown'}
            </div>
            <div style="color:#aaa;font-size:11px;margin-top:3px">
                Receiver selector +0xEA: ${observedReceivers.length} runtime links ·
                damage observations: ${(damageObs.rows || []).length}
            </div>
            <div style="color:#aaa;font-size:11px;margin-top:3px">
                Sec18 runtime: ${sec18.status || 'unavailable'} · consumer ${sec18.consumer || '?'} ·
                getter ${sec18.getter || '?'} · record stride ${sec18.stride || '?'}
            </div>
        </div>`;
    }
    let html = `<div class="section-detail">
        <div class="section-header">
            <h2>UNI File Sections — ${charInfo.name}</h2>
            <div class="desc">Select a section from the sidebar to inspect and edit its data.</div>
        </div>
        ${mappedHtml}
        <table class="record-table">
            <tr><th>Section</th><th>Name</th><th>Offset</th><th>Size</th><th>Type</th><th>Description</th></tr>`;
    for (const [sidStr, info] of secs) {
        const sid = parseInt(sidStr);
        html += `<tr class="record-row" data-sid="${sid}">
            <td class="rec-idx">${sid}</td>
            <td>${info.name}</td>
            <td class="rec-off">0x${info.offset.toString(16).toUpperCase().padStart(6,'0')}</td>
            <td class="rec-sz">${formatSize(info.size)}</td>
            <td>${info.has_records ? '<span style="color:#50fa7b">Records</span>' : 'Binary'}</td>
            <td style="color:#888;font-size:11px">${info.desc}</td>
        </tr>`;
    }
    html += `</table></div>`;
    content.innerHTML = html;

    content.querySelectorAll('.record-row').forEach(el => {
        el.addEventListener('click', () => {
            currentSection = parseInt(el.dataset.sid);
            currentRecord = null;
            hexOffset = 0;
            buildSidebar();
            showSectionDetail();
        });
    });
}

async function showSectionDetail() {
    const content = $('#content');
    const secInfo = charInfo.sections[String(currentSection)];
    if (!secInfo) return;

    content.innerHTML = '<div class="loading">Loading section data...</div>';

    let html = `<div class="section-detail">
        <div class="section-header">
            <h2>Section ${currentSection}: ${secInfo.name}</h2>
            <div class="desc">${secInfo.desc}</div>
            <div class="meta">
                <span>Offset: 0x${secInfo.offset.toString(16).toUpperCase().padStart(6,'0')}</span>
                <span>Size: ${secInfo.size} bytes (${formatSize(secInfo.size)})</span>
            </div>
        </div>`;

    if (secInfo.has_records) {
        // Fetch records
        const res = await fetch(`${API}/api/section_records?char=${currentChar}&section=${currentSection}`);
        const data = await res.json();

        html += `<div style="display:flex;gap:8px;align-items:center;margin:4px 0">
            <span style="font-size:13px;color:#e94560;font-weight:bold">${data.record_count} records</span>
            <button class="btn btn-secondary" id="toggleView" style="font-size:11px">Show Hex View</button>
        </div>`;

        html += `<table class="record-table" id="recordTable">
            <tr><th>#</th><th>Offset</th><th>Size</th><th>Data (hex)</th></tr>`;
        for (const rec of data.records) {
            html += `<tr class="record-row ${currentRecord===rec.index?'active':''}" data-ridx="${rec.index}">
                <td class="rec-idx">${rec.index}</td>
                <td class="rec-off">0x${rec.offset.toString(16).padStart(4,'0')}</td>
                <td class="rec-sz">${rec.size}</td>
                <td class="rec-hex">${rec.hex}</td>
            </tr>`;
        }
        html += `</table>`;

        // Record detail editor
        html += `<div id="recordEditor" style="margin-top:12px"></div>`;

        // Also prepare hex view (hidden by default)
        html += `<div id="hexViewContainer" style="display:none;margin-top:12px"></div>`;

        html += `</div>`;
        content.innerHTML = html;

        // Record click handlers
        content.querySelectorAll('.record-row').forEach(el => {
            el.addEventListener('click', async () => {
                currentRecord = parseInt(el.dataset.ridx);
                content.querySelectorAll('.record-row').forEach(r => r.classList.remove('active'));
                el.classList.add('active');
                await showRecordEditor(data.records[currentRecord]);
            });
        });

        // Toggle view button
        const toggleBtn = content.querySelector('#toggleView');
        if (toggleBtn) {
            toggleBtn.addEventListener('click', async () => {
                const table = content.querySelector('#recordTable');
                const hexC = content.querySelector('#hexViewContainer');
                const editor = content.querySelector('#recordEditor');
                if (table.style.display !== 'none') {
                    table.style.display = 'none';
                    if(editor) editor.style.display = 'none';
                    hexC.style.display = '';
                    toggleBtn.textContent = 'Show Record View';
                    await loadHexView(hexC);
                } else {
                    table.style.display = '';
                    if(editor) editor.style.display = '';
                    hexC.style.display = 'none';
                    toggleBtn.textContent = 'Show Hex View';
                }
            });
        }

        // Auto-select first record
        if (data.records.length > 0 && currentRecord === null) {
            currentRecord = 0;
            await showRecordEditor(data.records[0]);
        }
    } else {
        // Non-record section: show hex editor directly
        html += `</div>`;
        content.innerHTML = html;
        const hexC = document.createElement('div');
        hexC.id = 'hexViewContainer';
        content.querySelector('.section-detail').appendChild(hexC);
        await loadHexView(hexC);
    }

    status(`Section ${currentSection}: ${secInfo.name} — ${secInfo.size} bytes`);
}

async function showRecordEditor(rec) {
    const editor = $('#recordEditor');
    if (!editor) return;

    const bytes = rec.bytes;
    let html = `<div class="record-detail">
        <h3>Record ${rec.index} — ${rec.size} bytes (offset 0x${rec.offset.toString(16).padStart(4,'0')})</h3>
        <div class="byte-grid" id="byteGrid">`;
    for (let i = 0; i < bytes.length; i++) {
        const isZero = bytes[i] === '00';
        html += `<div class="byte-cell ${isZero?'zero':''}" data-bidx="${i}" title="Offset +${i} (0x${i.toString(16).padStart(2,'0')})">${bytes[i]}</div>`;
    }
    html += `</div>`;

    // Interpretation panel
    html += `<div class="field-editor" id="fieldEditor">
        <div class="field-group">
            <label>Selected Byte</label>
            <div style="display:flex;gap:4px">
                <input type="text" id="byteHex" maxlength="2" placeholder="--" style="width:40px">
                <span style="color:#888;font-size:11px;line-height:28px">hex</span>
            </div>
        </div>
        <div class="field-group">
            <label>As U8</label>
            <input type="number" id="byteU8" min="0" max="255" placeholder="--" style="width:60px">
        </div>
        <div class="field-group">
            <label>As I8</label>
            <input type="number" id="byteI8" min="-128" max="127" placeholder="--" style="width:60px" readonly>
        </div>`;

    // If 2+ bytes, show u16/i16
    if (bytes.length >= 2) {
        html += `<div class="field-group">
            <label>U16 (LE from sel)</label>
            <input type="number" id="valU16" min="0" max="65535" placeholder="--" style="width:80px">
        </div>
        <div class="field-group">
            <label>I16 (LE from sel)</label>
            <input type="number" id="valI16" min="-32768" max="32767" placeholder="--" style="width:80px" readonly>
        </div>`;
    }
    if (bytes.length >= 4) {
        html += `<div class="field-group">
            <label>U32 (LE from sel)</label>
            <input type="number" id="valU32" min="0" max="4294967295" placeholder="--" style="width:110px">
        </div>`;
    }

    html += `<div class="field-group" style="justify-content:flex-end">
            <label>&nbsp;</label>
            <button class="btn btn-success" id="applyRecBtn" style="margin-top:auto">Apply Changes</button>
        </div>
    </div>`;

    html += `</div>`;

    // Referenced Sprites panel — scan record for u16 values that are valid TD indices
    const numTiles = charInfo ? charInfo.num_tiles : 0;
    const tdCandidates = [];
    const seenTd = new Set();
    const MAX_SPRITE_PREVIEW = 24;  // limit for UI layout and request count
    for (let i = 0; i + 1 < bytes.length; i += 2) {
        const lo = parseInt(bytes[i], 16);
        const hi = parseInt(bytes[i + 1], 16);
        const val = lo | (hi << 8);
        if (val > 0 && val < numTiles && !seenTd.has(val)) {
            tdCandidates.push({ offset: i, td: val });
            seenTd.add(val);
            if (tdCandidates.length >= MAX_SPRITE_PREVIEW) break;
        }
    }
    if (tdCandidates.length > 0) {
        html += `<div class="record-sprites-panel">
            <div class="record-sprites-title">Referenced Sprites (${tdCandidates.length} unique u16 LE values matching Tile Descriptors)</div>
            <div class="record-sprites-grid" id="recSprites">`;
        for (const c of tdCandidates) {
            html += `<div class="rec-sprite-placeholder" data-td="${c.td}" data-off="${c.offset}">
                <div class="rec-sprite-img" id="rsp_${c.td}"><span style="color:#666">...</span></div>
                <div class="frame-sprite-label">TD ${c.td} (@+${c.offset})</div>
            </div>`;
        }
        html += `</div></div>`;
    }

    html += `</div>`;
    editor.innerHTML = html;

    // Load sprite thumbnails for referenced TDs
    if (tdCandidates.length > 0) {
        const pal = $('#palInput').value;
        for (const c of tdCandidates) {
            const imgEl = editor.querySelector(`#rsp_${c.td}`);
            if (!imgEl) continue;
            const img = new Image();
            img.src = `${API}/api/sprite?char=${currentChar}&td=${c.td}&pal=${pal}&scale=1`;
            img.alt = `TD ${c.td}`;
            img.style.imageRendering = 'pixelated';
            img.style.maxWidth = '80px';
            img.style.maxHeight = '80px';
            img.style.display = 'block';
            img.onload = () => { imgEl.innerHTML = ''; imgEl.appendChild(img); };
            img.onerror = () => { imgEl.innerHTML = '<span style="color:#666">—</span>'; };
        }

        // Click sprite → jump to Sprites tab
        editor.querySelectorAll('.rec-sprite-placeholder').forEach(el => {
            el.style.cursor = 'pointer';
            el.addEventListener('click', () => {
                const td = parseInt(el.dataset.td);
                currentTd = td;
                switchTab('sprites');
                const vm = $('#viewMode');
                if (vm) vm.value = 'single';
                showSingleSprite();
            });
        });
    }

    // Selected byte tracking
    let selectedByte = -1;
    const grid = editor.querySelectorAll('.byte-cell');
    grid.forEach(cell => {
        cell.addEventListener('click', () => {
            selectedByte = parseInt(cell.dataset.bidx);
            grid.forEach(c => c.classList.remove('selected'));
            cell.classList.add('selected');
            updateFieldValues(bytes, selectedByte);
        });
    });

    // Hex input handler
    const hexIn = editor.querySelector('#byteHex');
    const u8In = editor.querySelector('#byteU8');

    if (hexIn) {
        hexIn.addEventListener('input', () => {
            const v = parseInt(hexIn.value, 16);
            if (!isNaN(v) && v >= 0 && v <= 255 && selectedByte >= 0) {
                bytes[selectedByte] = v.toString(16).toUpperCase().padStart(2, '0');
                grid[selectedByte].textContent = bytes[selectedByte];
                grid[selectedByte].classList.toggle('zero', v === 0);
                grid[selectedByte].classList.add('modified');
                updateFieldValues(bytes, selectedByte);
            }
        });
    }

    if (u8In) {
        u8In.addEventListener('input', () => {
            const v = parseInt(u8In.value);
            if (!isNaN(v) && v >= 0 && v <= 255 && selectedByte >= 0) {
                bytes[selectedByte] = v.toString(16).toUpperCase().padStart(2, '0');
                grid[selectedByte].textContent = bytes[selectedByte];
                grid[selectedByte].classList.toggle('zero', v === 0);
                grid[selectedByte].classList.add('modified');
                hexIn.value = bytes[selectedByte];
                updateFieldValues(bytes, selectedByte);
            }
        });
    }

    const u16In = editor.querySelector('#valU16');
    if (u16In) {
        u16In.addEventListener('input', () => {
            const v = parseInt(u16In.value);
            if (!isNaN(v) && v >= 0 && v <= 65535 && selectedByte >= 0 && selectedByte + 1 < bytes.length) {
                const lo = v & 0xFF;
                const hi = (v >> 8) & 0xFF;
                bytes[selectedByte] = lo.toString(16).toUpperCase().padStart(2, '0');
                bytes[selectedByte + 1] = hi.toString(16).toUpperCase().padStart(2, '0');
                grid[selectedByte].textContent = bytes[selectedByte];
                grid[selectedByte + 1].textContent = bytes[selectedByte + 1];
                grid[selectedByte].classList.add('modified');
                grid[selectedByte + 1].classList.add('modified');
                updateFieldValues(bytes, selectedByte);
            }
        });
    }

    const u32In = editor.querySelector('#valU32');
    if (u32In) {
        u32In.addEventListener('input', () => {
            const v = parseInt(u32In.value);
            if (!isNaN(v) && v >= 0 && v <= 0xFFFFFFFF && selectedByte >= 0 && selectedByte + 3 < bytes.length) {
                for (let i = 0; i < 4; i++) {
                    const b = (v >> (i * 8)) & 0xFF;
                    bytes[selectedByte + i] = b.toString(16).toUpperCase().padStart(2, '0');
                    grid[selectedByte + i].textContent = bytes[selectedByte + i];
                    grid[selectedByte + i].classList.add('modified');
                }
                updateFieldValues(bytes, selectedByte);
            }
        });
    }

    // Apply button
    const applyBtn = editor.querySelector('#applyRecBtn');
    if (applyBtn) {
        applyBtn.addEventListener('click', () => applyRecordChanges(rec));
    }
}

function updateFieldValues(bytes, idx) {
    const v = parseInt(bytes[idx], 16);
    const hexIn = $('#byteHex');
    const u8In = $('#byteU8');
    const i8In = $('#byteI8');
    if (hexIn) hexIn.value = bytes[idx];
    if (u8In) u8In.value = v;
    if (i8In) i8In.value = v > 127 ? v - 256 : v;

    if (idx + 1 < bytes.length) {
        const lo = parseInt(bytes[idx], 16);
        const hi = parseInt(bytes[idx + 1], 16);
        const u16 = lo | (hi << 8);
        const i16 = u16 > 32767 ? u16 - 65536 : u16;
        const u16In = $('#valU16');
        const i16In = $('#valI16');
        if (u16In) u16In.value = u16;
        if (i16In) i16In.value = i16;
    }

    if (idx + 3 < bytes.length) {
        let u32 = 0;
        for (let i = 0; i < 4; i++) u32 |= (parseInt(bytes[idx + i], 16) << (i * 8));
        const u32In = $('#valU32');
        if (u32In) u32In.value = u32 >>> 0;
    }
}

async function applyRecordChanges(rec) {
    // Collect all modified bytes from the byte grid
    const grid = document.querySelectorAll('#byteGrid .byte-cell');
    const allBytes = [];
    grid.forEach(cell => {
        allBytes.push(cell.textContent.trim());
    });

    const res = await fetch(`${API}/api/update_bytes`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
            char: currentChar,
            section: currentSection,
            offset: rec.offset,
            bytes: allBytes,
        }),
    });
    const result = await res.json();
    if (result.ok) {
        status(`✓ Updated ${result.bytes_written} bytes at section ${currentSection} offset 0x${rec.offset.toString(16)}`);
        $('#modBadge').style.display = '';
        charInfo.modified = true;
        // Refresh record data
        showSectionDetail();
    } else {
        status(`✗ Error: ${result.error}`);
    }
}

// ---- Hex view ----
async function loadHexView(container) {
    const res = await fetch(`${API}/api/section_hex?char=${currentChar}&section=${currentSection}&offset=${hexOffset}&length=${HEX_PAGE}`);
    const data = await res.json();

    let html = `<div class="hex-toolbar">
        <button class="btn btn-secondary" id="hexPrev" ${hexOffset<=0?'disabled':''}>◀ Prev</button>
        <span style="font-size:12px;font-family:monospace">
            0x${hexOffset.toString(16).toUpperCase().padStart(4,'0')} — 0x${(hexOffset+data.view_length-1).toString(16).toUpperCase().padStart(4,'0')}
            / ${data.section_size} bytes
        </span>
        <button class="btn btn-secondary" id="hexNext" ${hexOffset+HEX_PAGE>=data.section_size?'disabled':''}>Next ▶</button>
        <span style="flex:1"></span>
        <label style="font-size:11px;color:#888">Edit byte:</label>
        <input type="text" class="hex-input" id="hexEditInput" maxlength="2" placeholder="--">
        <button class="btn" id="hexApply">Apply</button>
    </div>`;

    html += `<div class="hex-editor">`;
    const bytes = data.hex;
    const COLS = 16;
    for (let row = 0; row < bytes.length; row += COLS) {
        const rowOff = hexOffset + row;
        html += `<div class="hex-row">`;
        html += `<span class="hex-offset">${rowOff.toString(16).toUpperCase().padStart(6,'0')}</span>`;
        html += `<span class="hex-bytes">`;
        let ascii = '';
        for (let col = 0; col < COLS; col++) {
            const idx = row + col;
            if (idx < bytes.length) {
                const b = bytes[idx];
                const val = parseInt(b, 16);
                const cls = val === 0 ? 'zero' : '';
                html += `<span class="hex-byte ${cls}" data-off="${rowOff + col}" title="Offset 0x${(rowOff+col).toString(16)}">${b}</span>`;
                ascii += (val >= 32 && val < 127) ? String.fromCharCode(val) : '.';
            } else {
                html += `<span class="hex-byte" style="visibility:hidden">  </span>`;
                ascii += ' ';
            }
            if (col === 7) html += `<span style="width:8px"></span>`;
        }
        html += `</span>`;
        html += `<span class="hex-ascii">${escapeHtml(ascii)}</span>`;
        html += `</div>`;
    }
    html += `</div>`;
    container.innerHTML = html;

    // Hex byte click → select for editing
    let selectedHexOff = -1;
    container.querySelectorAll('.hex-byte').forEach(el => {
        el.addEventListener('click', () => {
            container.querySelectorAll('.hex-byte').forEach(e => e.classList.remove('editing'));
            el.classList.add('editing');
            selectedHexOff = parseInt(el.dataset.off);
            const input = container.querySelector('#hexEditInput');
            if (input) { input.value = el.textContent.trim(); input.focus(); input.select(); }
        });
    });

    // Navigation
    const prevBtn = container.querySelector('#hexPrev');
    const nextBtn = container.querySelector('#hexNext');
    if (prevBtn) prevBtn.addEventListener('click', () => { hexOffset = Math.max(0, hexOffset - HEX_PAGE); loadHexView(container); });
    if (nextBtn) nextBtn.addEventListener('click', () => { hexOffset += HEX_PAGE; loadHexView(container); });

    // Apply hex edit
    const applyBtn = container.querySelector('#hexApply');
    const editInput = container.querySelector('#hexEditInput');
    if (applyBtn && editInput) {
        const doApply = async () => {
            if (selectedHexOff < 0) { status('Select a byte first'); return; }
            const val = editInput.value.trim();
            if (!/^[0-9a-fA-F]{1,2}$/.test(val)) { status('Invalid hex value'); return; }
            const res = await fetch(`${API}/api/update_bytes`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({
                    char: currentChar,
                    section: currentSection,
                    offset: selectedHexOff,
                    bytes: [val.toUpperCase().padStart(2, '0')],
                }),
            });
            const result = await res.json();
            if (result.ok) {
                status(`✓ Byte at 0x${selectedHexOff.toString(16)} set to 0x${val.toUpperCase().padStart(2,'0')}`);
                $('#modBadge').style.display = '';
                charInfo.modified = true;
                loadHexView(container);
            } else {
                status(`✗ Error: ${result.error}`);
            }
        };
        applyBtn.addEventListener('click', doApply);
        editInput.addEventListener('keydown', (e) => { if (e.key === 'Enter') doApply(); });
    }
}

// ---- Downloads & Reset ----
function downloadUni() {
    if (!currentChar) return;
    window.location.href = `${API}/api/download_uni?char=${currentChar}`;
    status('Downloading modified UNI file...');
}

async function resetChanges() {
    if (!currentChar) return;
    if (!confirm('Reset all changes to ' + charInfo.name + '?')) return;
    const res = await fetch(`${API}/api/reset_changes`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ char: currentChar }),
    });
    const result = await res.json();
    if (result.ok) {
        charInfo.modified = false;
        $('#modBadge').style.display = 'none';
        status('Changes reset');
        if (currentTab === 'sections' && currentSection !== null) showSectionDetail();
    }
}

// ---- Keyboard ----
function onKey(e) {
    if (e.target.tagName === 'INPUT' || e.target.tagName === 'SELECT') return;
    if (currentTab === 'sprites') {
        const vm = $('#viewMode');
        if (vm && vm.value === 'single') {
            if (e.key === 'ArrowLeft' && currentTd > 0) { currentTd--; showSingleSprite(); e.preventDefault(); }
            if (e.key === 'ArrowRight' && currentTd < charInfo.num_tiles - 1) { currentTd++; showSingleSprite(); e.preventDefault(); }
        }
    } else if (currentTab === 'animations' && currentActionAct >= 0 && animFrames.length > 0) {
        if (e.key === 'ArrowLeft') {
            e.preventDefault();
            if (animFramePos > 0) { animFramePos--; stopAnimPlay(); showAnimPlayer(); }
        } else if (e.key === 'ArrowRight') {
            e.preventDefault();
            if (animFramePos < animFrames.length - 1) { animFramePos++; stopAnimPlay(); showAnimPlayer(); }
        } else if (e.key === ' ') {
            e.preventDefault();
            if (animPlaying) stopAnimPlay(); else startAnimPlay();
            showAnimPlayer();
        }
    }
}

// ---- Runtime Animations Tab → links to /anims ----
async function showRuntimeAnimationsTab() {
    const content = $('#content');
    const charParam = currentChar ? `?char=${currentChar}` : '';
    content.innerHTML = `<div class="section-detail" style="display:flex;flex-direction:column;height:100%">
        <div class="section-header" style="display:flex;align-items:center;gap:12px">
            <h2>Animation Viewer</h2>
            <a href="/anims${charParam}" target="_blank" class="btn btn-primary" style="font-size:12px;padding:4px 12px">Open in new tab ↗</a>
            <span style="color:#888;font-size:11px">Full slot-aware animation viewer with frame data, hitbox inheritance, startup/active/recovery</span>
        </div>
        <iframe src="/anims" style="flex:1;border:none;min-height:600px" id="animsIframe"></iframe>
    </div>`;
    status('Animation viewer loaded (slot-aware v2 model)');
}

// ---- Utilities ----
function hex2(n) { return n.toString(16).padStart(2, '0'); }
function formatSize(n) {
    if (n >= 1024*1024) return (n/1024/1024).toFixed(1) + ' MB';
    if (n >= 1024) return (n/1024).toFixed(1) + ' KB';
    return n + ' B';
}
function escapeHtml(s) { return s.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;'); }
function status(msg) { $('#status-bar').textContent = msg; }

init();

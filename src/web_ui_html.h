#pragma once

#include <pgmspace.h>

// FieldBuddy FPV Field Station - Responsive Web Interface (Desktop Sidebar + Mobile Bottom-Nav)
// Uses the exact M5Stack CoreS3 dark slate & cyan/ice palette + live FieldBuddy wandering eyes
// 100% self-contained (zero external assets / offline Hotspot ready)
static const char WEB_UI_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#070B12">
<title>FieldBuddy – FPV Field Station</title>
<style>
:root{
  --bg:#070B12;
  --sidebar:#0D1219;
  --header:#121820;
  --card:#121820;
  --card2:#1E293B;
  --bd:#334155;
  --bd2:#475569;
  --tx:#F8FAFC;
  --mu:#94A3B8;
  --cy:#38BDF8;
  --cy-dk:#0C2D48;
  --ice:#8CE8FF;
  --gn:#22C55E;
  --gn-dk:#0A331B;
  --am:#F59E0B;
  --am-dk:#3D2605;
  --pu:#A78BFA;
  --pu-dk:#241B4B;
  --rd:#EF4444;
  --rd-dk:#3F1215;
  --radius:10px;
  --sidebar-w:234px;
  --header-h:54px;
  --footer-h:30px;
  --bnav-h:62px;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;padding:0;height:100%;background:var(--bg);color:var(--tx);
  font-family:system-ui,-apple-system,"Segoe UI",Roboto,Helvetica,Arial,sans-serif;
  font-size:14px;line-height:1.45;overflow-x:hidden}
button,input,select{font-family:inherit}

/* ================= APP SHELL ================= */
.app{display:flex;flex-direction:column;min-height:100vh}

/* Top Header (M5Stack CoreS3 Style) */
.topbar{
  position:sticky;top:0;z-index:40;height:var(--header-h);
  background:var(--header);border-bottom:1px solid var(--bd);
  display:flex;align-items:center;justify-content:space-between;
  padding:0 16px;gap:12px;
}
.brand{display:flex;align-items:center;gap:10px;min-width:0}
.brand-logo{
  width:32px;height:32px;border-radius:8px;flex-shrink:0;
  background:linear-gradient(135deg,var(--cy),#0284C7);
  color:#070B12;display:flex;align-items:center;justify-content:center;
  box-shadow:0 0 0 1px rgba(56,189,248,.45);
}
.brand-txt{min-width:0}
.brand-title{font-weight:800;font-size:1rem;letter-spacing:.04em;color:var(--tx);
  white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.brand-title span{color:var(--cy)}
.brand-sub{font-size:.72rem;color:var(--mu);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}

.top-status{display:flex;align-items:center;gap:8px;flex-wrap:nowrap}
.chip{
  display:inline-flex;align-items:center;gap:6px;
  padding:5px 10px;border-radius:999px;font-size:.76rem;font-weight:700;
  background:var(--card2);border:1px solid var(--bd);color:var(--tx);white-space:nowrap;
}
.chip.ok{border-color:rgba(34,197,94,.55);background:var(--gn-dk);color:var(--gn)}
.chip.warn{border-color:rgba(245,158,11,.55);background:var(--am-dk);color:var(--am)}
.chip.err{border-color:rgba(239,68,68,.55);background:var(--rd-dk);color:var(--rd)}
.chip.cy{border-color:rgba(56,189,248,.55);background:var(--cy-dk);color:var(--cy)}
.chip.pu{border-color:rgba(167,139,250,.55);background:var(--pu-dk);color:var(--pu)}
.chip.btn-chip{cursor:pointer;transition:transform .1s,border-color .15s}
.chip.btn-chip:active{transform:scale(.96)}
.dot{width:8px;height:8px;border-radius:50%;background:currentColor;display:inline-block;flex-shrink:0}
.pulse{animation:pulse 1.6s infinite}
@keyframes pulse{0%,100%{opacity:1}50%{opacity:.35}}

/* Main Body = Sidebar + Content */
.shell{display:flex;flex:1;min-height:calc(100vh - var(--header-h) - var(--footer-h))}

/* Desktop Left Sidebar */
.sidebar{
  width:var(--sidebar-w);flex-shrink:0;background:var(--sidebar);
  border-right:1px solid var(--bd);display:flex;flex-direction:column;
  padding:12px 0 12px;position:sticky;top:var(--header-h);
  height:calc(100vh - var(--header-h) - var(--footer-h));overflow-y:auto;
}

/* FieldBuddy Live Eyes Widget (Desktop Sidebar) */
.bot-box{
  margin:0 12px 10px;padding:7px;border-radius:12px;
  background:#05080D;border:1px solid var(--bd);cursor:pointer;
  transition:border-color .15s,transform .12s;
}
.bot-box:hover{border-color:var(--cy);transform:translateY(-1px)}
.bot-screen{
  width:100%;aspect-ratio:4/3;background:#000;border-radius:8px;
  overflow:hidden;border:1px solid #1E293B;position:relative;
}
.bot-screen canvas{display:block;width:100%;height:100%}
.bot-meta{
  display:flex;align-items:center;justify-content:space-between;
  padding:6px 3px 1px;font-size:.72rem;color:var(--mu);font-weight:700;
}
.bot-mood{color:var(--ice);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}

/* Mobile FieldBuddy Eyes Banner (hidden on desktop) */
.mob-bot-card{
  display:none;align-items:center;gap:12px;padding:10px 12px;margin-bottom:11px;
  background:var(--card);border:1px solid var(--bd);border-radius:var(--radius);
  cursor:pointer;
}
.mob-bot-screen{
  width:116px;height:87px;flex-shrink:0;background:#000;border-radius:9px;
  border:1px solid var(--bd);overflow:hidden;
}
.mob-bot-screen canvas{display:block;width:100%;height:100%}
.mob-bot-info{min-width:0;flex:1}
.mob-bot-title{font-weight:800;font-size:.95rem;display:flex;align-items:center;gap:6px}
.mob-bot-mood{font-size:.82rem;font-weight:700;margin-top:2px}
.mob-bot-hint{font-size:.72rem;color:var(--mu);margin-top:5px}

/* Fullscreen Eyes Overlay */
.eyes-modal{
  position:fixed;inset:0;z-index:120;background:#000;
  display:none;flex-direction:column;align-items:center;justify-content:center;
  cursor:pointer;user-select:none;
}
.eyes-modal.open{display:flex}
.eyes-modal canvas{width:min(94vw,640px);aspect-ratio:4/3;display:block}
.eyes-modal-hint{
  position:fixed;bottom:22px;left:50%;transform:translateX(-50%);
  font-size:.78rem;color:var(--mu);background:rgba(18,24,32,.85);
  padding:6px 14px;border-radius:99px;border:1px solid var(--bd);
}

.nav-sec{font-size:.68rem;text-transform:uppercase;letter-spacing:.08em;color:var(--mu);
  padding:8px 18px 5px;font-weight:700}
.nav-item{
  display:flex;align-items:center;gap:11px;width:100%;
  padding:10px 16px;background:none;border:0;border-left:3px solid transparent;
  color:#CBD5E1;font-size:.87rem;font-weight:600;cursor:pointer;text-align:left;
  transition:background .15s,color .15s,border-color .15s;position:relative;
}
.nav-item svg{width:18px;height:18px;flex-shrink:0;opacity:.75}
.nav-item:hover{background:rgba(56,189,248,.07);color:var(--tx)}
.nav-item.active{
  background:var(--cy-dk);border-left-color:var(--cy);color:var(--cy);
}
.nav-item.active svg{opacity:1;color:var(--cy)}
.nav-badge{
  margin-left:auto;font-size:.68rem;font-weight:700;padding:1px 6px;border-radius:99px;
  background:var(--card2);color:var(--mu);border:1px solid var(--bd);
}
.nav-badge.on{background:var(--gn-dk);color:var(--gn);border-color:rgba(34,197,94,.5)}
.nav-badge.cy{background:var(--cy-dk);color:var(--ice);border-color:rgba(56,189,248,.5)}
.nav-badge.am{background:var(--am-dk);color:var(--am);border-color:rgba(245,158,11,.5)}

.sidebar-foot{
  margin-top:auto;padding:10px 16px 0;border-top:1px solid var(--bd);
  font-size:.74rem;color:var(--mu);display:flex;flex-direction:column;gap:4px;
}
.sidebar-foot code{color:var(--cy);background:var(--bg);padding:2px 6px;border-radius:4px;font-size:.73rem;border:1px solid #1E293B}

/* Content Area */
.main{flex:1;min-width:0;padding:18px 22px 26px;max-width:1180px}
.view{display:none}
.view.active{display:block;animation:fadeIn .16s ease}
@keyframes fadeIn{from{opacity:0;transform:translateY(3px)}to{opacity:1;transform:none}}

.page-head{
  display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;
  gap:10px;margin-bottom:16px;padding-bottom:12px;border-bottom:1px solid var(--bd);
}
.page-head h1{margin:0;font-size:1.25rem;font-weight:800;display:flex;align-items:center;gap:9px;color:var(--tx)}
.page-head p{margin:3px 0 0;color:var(--mu);font-size:.84rem}

/* Mobile Sub-Tabs */
.subtabs{display:none;gap:6px;background:var(--sidebar);padding:4px;border-radius:10px;
  border:1px solid var(--bd);margin-bottom:14px}
.subtab{flex:1;border:0;background:transparent;color:var(--mu);padding:8px 10px;
  border-radius:7px;font-weight:700;font-size:.82rem;cursor:pointer}
.subtab.active{background:var(--cy-dk);color:var(--cy);box-shadow:inset 0 0 0 1px var(--cy)}

/* Cards & Grids */
.grid-2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px;margin-bottom:14px}
.grid-4{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin-bottom:14px}
.card{
  background:var(--card);border:1px solid var(--bd);border-radius:var(--radius);
  padding:15px 16px;margin-bottom:14px;
}
.grid-2 .card,.grid-4 .card{margin-bottom:0}
.card-h{
  display:flex;align-items:center;justify-content:space-between;gap:8px;
  font-size:.76rem;font-weight:800;text-transform:uppercase;letter-spacing:.07em;
  color:var(--cy);margin:0 0 12px;padding-bottom:8px;border-bottom:1px solid #1E293B;
}
.card-h span.subh{color:var(--mu);font-weight:600;text-transform:none;letter-spacing:0;font-size:.78rem}

/* KPI Metric Tiles */
.kpi{background:var(--card);border:1px solid var(--bd);border-radius:var(--radius);padding:13px 14px}
.kpi-lbl{font-size:.72rem;text-transform:uppercase;letter-spacing:.06em;color:var(--mu);font-weight:700}
.kpi-val{font-size:1.38rem;font-weight:800;margin-top:4px;letter-spacing:-.01em}
.kpi-sub{font-size:.74rem;color:var(--mu);margin-top:2px}

/* Key-Value Rows */
.kv{display:flex;justify-content:space-between;align-items:center;gap:12px;
  padding:7px 0;border-bottom:1px solid #1E293B;font-size:.88rem}
.kv:last-child{border-bottom:0;padding-bottom:0}
.kv .k{color:var(--mu)}
.kv .v{font-weight:700;text-align:right;word-break:break-word}

.c-ok{color:var(--gn)}.c-am{color:var(--am)}.c-cy{color:var(--cy)}.c-ice{color:var(--ice)}.c-pu{color:var(--pu)}.c-rd{color:var(--rd)}.c-mu{color:var(--mu)}

/* Buttons (matching M5Stack CoreS3 button styles) */
.actions{display:flex;flex-wrap:wrap;gap:9px;margin-top:12px}
.btn,a.btn{
  display:inline-flex;align-items:center;justify-content:center;gap:7px;
  min-height:38px;padding:8px 14px;border-radius:8px;font-size:.84rem;font-weight:700;
  text-decoration:none;cursor:pointer;border:1px solid var(--bd);
  background:var(--card2);color:var(--tx);transition:background .15s,border-color .15s,transform .08s;
}
.btn:hover,a.btn:hover{border-color:var(--cy);background:#253349}
.btn:active,a.btn:active{transform:scale(.98)}
.btn:disabled{opacity:.42;cursor:not-allowed;transform:none}
.btn.cy{background:var(--cy-dk);border-color:var(--cy);color:var(--cy)}
.btn.cy:hover{background:#113D61}
.btn.gn{background:var(--gn-dk);border-color:var(--gn);color:var(--gn)}
.btn.gn:hover{background:#0E4524}
.btn.am{background:var(--am-dk);border-color:var(--am);color:var(--am)}
.btn.am:hover{background:#523307}
.btn.pu{background:var(--pu-dk);border-color:var(--pu);color:var(--pu)}
.btn.pu:hover{background:#322466}
.btn.rd{background:var(--rd-dk);border-color:var(--rd);color:var(--rd)}
.btn.rd:hover{background:#55181C}
.btn.sm{min-height:32px;padding:5px 11px;font-size:.78rem}

/* Quick Action Tiles on Dashboard (identical color coding to CoreS3 bottom buttons!) */
.qa-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}
.qa-btn{
  display:flex;flex-direction:column;align-items:flex-start;gap:4px;
  padding:13px 14px;border-radius:10px;border:1px solid var(--bd);
  background:var(--card2);color:var(--tx);cursor:pointer;text-align:left;
  transition:border-color .15s,background .15s,transform .08s;
}
.qa-btn:hover{border-color:var(--cy);background:#253349}
.qa-btn:active{transform:scale(.98)}
.qa-btn:disabled{opacity:.42;cursor:not-allowed;transform:none}
.qa-btn .qa-top{font-size:.7rem;text-transform:uppercase;letter-spacing:.06em;color:var(--mu);font-weight:700}
.qa-btn .qa-main{font-size:1rem;font-weight:800}
.qa-btn.on-am{border-color:var(--am);background:var(--am-dk);color:var(--am)}
.qa-btn.on-gn{border-color:var(--gn);background:var(--gn-dk);color:var(--gn)}
.qa-btn.on-pu{border-color:var(--pu);background:var(--pu-dk);color:var(--pu)}
.qa-btn.on-cy{border-color:var(--ice);background:#0B2B38;color:var(--ice)}

/* Emotion Trigger Buttons */
.emo-bar{display:flex;flex-wrap:wrap;gap:7px}
.emo-btn{
  border:1px solid var(--bd);background:var(--bg);color:var(--tx);
  border-radius:9px;padding:7px 11px;font-size:.8rem;font-weight:700;cursor:pointer;
  display:inline-flex;align-items:center;gap:5px;transition:all .14s;
}
.emo-btn:hover{border-color:var(--cy);background:#152030}
.emo-btn.active{border-color:var(--ice);background:#0B2B38;color:var(--ice);box-shadow:0 0 0 1px rgba(140,232,255,.35)}
.emo-btn.love.active{border-color:#FF4D8D;background:#3B0B1E;color:#FF85B3}
.emo-btn.angry.active{border-color:var(--rd);background:var(--rd-dk);color:#FCA5A5}
.modal-emos{
  display:flex;flex-wrap:wrap;justify-content:center;gap:7px;max-width:560px;margin-top:14px;
}
.modal-dur{
  display:flex;flex-wrap:wrap;align-items:center;justify-content:center;gap:6px;
  margin-top:10px;padding:6px 10px;border-radius:10px;
  background:rgba(18,24,32,.85);border:1px solid var(--bd);
}
.modal-dur-lbl{font-size:.74rem;font-weight:700;color:var(--mu);text-transform:uppercase;letter-spacing:.05em;margin-right:4px}
.dur-btn{
  border:1px solid var(--bd);background:var(--bg);color:var(--mu);
  border-radius:7px;padding:4px 10px;font-size:.76rem;font-weight:700;cursor:pointer;transition:all .14s;
}
.dur-btn:hover{border-color:var(--cy);color:var(--tx)}
.dur-btn.active{border-color:var(--cy);background:#0C2D48;color:var(--ice)}

/* Progress Bars */
.pbar-wrap{margin:10px 0}
.pbar-lbl{display:flex;justify-content:space-between;font-size:.78rem;color:var(--mu);margin-bottom:5px}
.pbar-bg{height:12px;background:#05080D;border:1px solid var(--bd);border-radius:99px;overflow:hidden}
.pbar-fill{height:100%;width:0%;background:linear-gradient(90deg,var(--cy),var(--gn));transition:width .25s ease}
.pbar-fill.cy{background:linear-gradient(90deg,var(--cy),var(--ice))}
.pbar-fill.pu{background:linear-gradient(90deg,var(--pu),var(--cy))}
.pbar-fill.am{background:linear-gradient(90deg,var(--am),#FBBF24)}
.pbar-fill.rd{background:linear-gradient(90deg,var(--rd),#F87171)}

/* Device Load / Resource Monitor */
.dev-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}
.dev-stat{background:var(--bg);border:1px solid var(--bd);border-radius:10px;padding:10px 12px}
.dev-stat-top{display:flex;justify-content:space-between;align-items:baseline;gap:8px;margin-bottom:6px}
.dev-stat-lbl{font-size:.73rem;font-weight:700;text-transform:uppercase;letter-spacing:.05em;color:var(--mu)}
.dev-stat-val{font-size:1.05rem;font-weight:800}
.dev-stat-sub{font-size:.73rem;color:var(--mu);margin-top:5px}
.dev-mini-grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:8px;margin-top:10px}
.dev-mini{background:var(--bg);border:1px solid var(--bd);border-radius:9px;padding:8px 10px}
.dev-mini .k{font-size:.68rem;text-transform:uppercase;letter-spacing:.05em;color:var(--mu);font-weight:700}
.dev-mini .v{font-size:.92rem;font-weight:800;margin-top:2px}
@media(max-width:720px){.dev-grid{grid-template-columns:1fr}.dev-mini-grid{grid-template-columns:repeat(2,minmax(0,1fr))}}

/* Toggle Switches (CoreS3 Cyan/Green style) */
.sw-list{display:flex;flex-direction:column;gap:8px}
.sw-row{
  display:flex;align-items:center;justify-content:space-between;gap:12px;
  padding:10px 12px;background:var(--bg);border:1px solid var(--bd);border-radius:8px;
  cursor:pointer;user-select:none;
}
.sw-row:hover{border-color:var(--bd2)}
.sw-row.on{border-color:rgba(56,189,248,.6)}
.sw-lbl{font-weight:600;font-size:.88rem}
.sw-desc{font-size:.75rem;color:var(--mu)}
.switch{
  width:44px;height:24px;border-radius:99px;background:#334155;position:relative;
  flex-shrink:0;transition:background .18s;
}
.switch::after{
  content:"";position:absolute;top:3px;left:3px;width:18px;height:18px;
  border-radius:50%;background:#F8FAFC;transition:transform .18s;
}
.sw-row.on .switch{background:var(--cy)}
.sw-row.on .switch::after{transform:translateX(20px)}

/* Form Fields */
.form-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}
.field label{display:block;font-size:.76rem;font-weight:700;color:var(--mu);margin-bottom:5px;text-transform:uppercase;letter-spacing:.04em}
input[type=text],input[type=password],select{
  width:100%;min-height:40px;padding:8px 11px;border-radius:8px;
  background:var(--bg);color:var(--tx);border:1px solid var(--bd);font-size:.88rem;
}
input:focus,select:focus{outline:none;border-color:var(--cy)}

/* Wi-Fi Scan List */
.net-list{display:flex;flex-direction:column;gap:7px;margin-top:10px;max-height:240px;overflow-y:auto}
.net-row{
  display:flex;align-items:center;justify-content:space-between;gap:10px;
  padding:9px 12px;border-radius:8px;background:var(--bg);border:1px solid var(--bd);
  cursor:pointer;font-size:.86rem;font-weight:600;
}
.net-row:hover{border-color:var(--cy);background:#152030}

/* File List */
.flist{display:flex;flex-direction:column;gap:7px;margin-top:10px}
.frow{
  display:flex;align-items:center;justify-content:space-between;gap:10px;
  padding:9px 12px;border-radius:8px;background:var(--bg);border:1px solid var(--bd);
}
.frow-info{min-width:0}
.frow-name{font-weight:700;font-size:.86rem;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.frow-meta{font-size:.74rem;color:var(--mu)}

/* Dropzone for OTA */
.dropzone{
  display:block;border:2px dashed var(--bd);border-radius:10px;padding:18px 14px;
  text-align:center;background:var(--bg);cursor:pointer;margin:10px 0;transition:border-color .15s;
}
.dropzone:hover{border-color:var(--cy)}
.dropzone input{display:none}
.dropzone strong{display:block;color:var(--cy);margin-bottom:3px}
.dropzone span{font-size:.8rem;color:var(--mu)}

/* GPS Big Hero */
.gps-hero{display:flex;align-items:center;justify-content:space-between;gap:16px;flex-wrap:wrap;margin-bottom:10px}
.gps-big{font-size:2.6rem;font-weight:900;line-height:1;letter-spacing:-.02em}
.gps-big small{font-size:.95rem;font-weight:700;color:var(--mu);margin-left:6px}
.sat-chips{display:flex;flex-wrap:wrap;gap:6px;margin:8px 0 2px}
.sat-chip{
  display:inline-flex;align-items:center;gap:5px;padding:3px 8px;border-radius:99px;
  font-size:.72rem;font-weight:700;background:var(--bg);border:1px solid var(--bd);color:var(--tx);
}
.sat-chip b{color:var(--cy)}
.sat-tbl-wrap{overflow-x:auto;margin-top:8px}
.sat-tbl{width:100%;border-collapse:collapse;font-size:.82rem}
.sat-tbl th{
  text-align:left;font-size:.7rem;text-transform:uppercase;letter-spacing:.05em;
  color:var(--mu);padding:7px 8px;border-bottom:1px solid var(--bd);font-weight:700;
}
.sat-tbl td{padding:7px 8px;border-bottom:1px solid rgba(30,45,66,.55);vertical-align:middle}
.sat-tbl tr:last-child td{border-bottom:none}
.sat-tbl tr.sat-used{background:rgba(34,197,94,.055)}
.gnss-pill{
  display:inline-block;min-width:54px;text-align:center;padding:2px 7px;border-radius:6px;
  font-size:.7rem;font-weight:800;letter-spacing:.03em;border:1px solid var(--bd);
}
.g-gps{background:#092538;color:#38BDF8;border-color:#0369A1}
.g-gal{background:#1F1238;color:#C084FC;border-color:#7E22CE}
.g-glo{background:#2E1C07;color:#FBBF24;border-color:#B45309}
.g-bds{background:#082D19;color:#4ADE80;border-color:#15803D}
.g-qzss{background:#0E1E3B;color:#60A5FA;border-color:#1D4ED8}
.g-sbas{background:#151E2B;color:#94A3B8;border-color:#334155}
.sat-id{font-family:ui-monospace,Consolas,monospace;font-weight:700;color:var(--tx)}
.snr-cell{display:flex;align-items:center;gap:8px;min-width:120px}
.snr-track{flex:1;height:10px;background:#05080D;border:1px solid var(--bd);border-radius:99px;overflow:hidden}
.snr-bar{height:100%;border-radius:99px;transition:width .25s ease}
.snr-val{font-family:ui-monospace,Consolas,monospace;font-size:.76rem;font-weight:700;min-width:48px;text-align:right;color:var(--tx)}
.sat-st{
  display:inline-block;padding:2px 7px;border-radius:99px;font-size:.7rem;font-weight:700;white-space:nowrap;
  border:1px solid var(--bd);background:var(--bg);color:var(--mu);
}
.sat-st.used{background:var(--gn-dk);border-color:var(--gn);color:var(--gn)}
.sat-st.lock{background:#0B2B38;border-color:var(--cy);color:var(--ice)}
.sat-st.acq{background:var(--am-dk);border-color:var(--am);color:var(--am)}
.sat-st.bad{background:var(--rd-dk);border-color:var(--rd);color:var(--rd)}
.sat-empty{padding:16px 8px;text-align:center;color:var(--mu);font-size:.84rem;line-height:1.5}
.wx-hero{display:flex;align-items:center;justify-content:space-between;gap:14px;flex-wrap:wrap}
.wx-main{display:flex;align-items:center;gap:14px}
.wx-ico{font-size:2.8rem;line-height:1}
.wx-temp{font-size:2.5rem;font-weight:900;line-height:1;letter-spacing:-.02em}
.wx-loc{font-size:.9rem;font-weight:700;color:var(--ice);margin-top:4px}
.wx-fc-grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px}
.wx-slot{background:var(--bg);border:1px solid var(--bd);border-radius:9px;padding:10px;text-align:center}
.wx-slot-t{font-size:.74rem;color:var(--mu);font-weight:700}
.wx-slot-i{font-size:1.5rem;margin:4px 0}
.wx-slot-v{font-size:1.1rem;font-weight:800}
.wx-slot-m{font-size:.74rem;color:var(--cy);margin-top:3px}
.log-box{
  margin:0;padding:10px 12px;border-radius:8px;background:#05080D;border:1px solid var(--bd);
  color:#CBD5E1;font-family:ui-monospace,Consolas,monospace;font-size:.73rem;line-height:1.45;
  max-height:260px;overflow:auto;white-space:pre-wrap;word-break:break-word;
}
.dg-pill-list{display:flex;flex-wrap:wrap;gap:6px;margin-top:6px}
.dg-pill{
  display:inline-flex;align-items:center;gap:5px;padding:4px 9px;border-radius:999px;
  font-size:.74rem;font-weight:700;background:var(--bg);border:1px solid var(--bd);color:var(--mu);
}
.dg-pill.ok{background:var(--gn-dk);border-color:var(--gn);color:var(--gn)}
.dg-pill.am{background:var(--am-dk);border-color:var(--am);color:var(--am)}
.dg-pill.rd{background:var(--rd-dk);border-color:var(--rd);color:var(--rd)}
.dg-pill.cy{background:var(--cy-dk);border-color:var(--cy);color:var(--ice)}
.dg-pill.pu{background:var(--pu-dk);border-color:var(--pu);color:var(--pu)}
.rc-list{display:flex;flex-direction:column;gap:7px}
.rc-row{display:grid;grid-template-columns:68px 1fr 48px;align-items:center;gap:8px;font-size:.8rem}
.rc-lbl{font-weight:700;color:var(--mu)}
.rc-track{position:relative;height:14px;background:#05080D;border:1px solid var(--bd);border-radius:99px;overflow:hidden}
.rc-mid{position:absolute;top:0;bottom:0;left:50%;width:1px;background:#475569;z-index:2}
.rc-fill{height:100%;background:linear-gradient(90deg,#0284C7,#38BDF8);transition:width .08s linear}
.rc-fill.aux{background:linear-gradient(90deg,#7E22CE,#A78BFA)}
.rc-val{font-family:ui-monospace,Consolas,monospace;font-weight:700;text-align:right;font-size:.78rem}
.horiz-wrap{display:flex;align-items:center;gap:14px;flex-wrap:wrap}
.horiz-cv{width:170px;height:132px;border-radius:10px;border:1px solid var(--bd);background:#05080D;flex-shrink:0}
.prof-row{display:flex;flex-wrap:wrap;gap:7px;margin-top:6px}
.prof-btn{
  flex:1 1 70px;min-height:38px;border-radius:8px;border:1px solid var(--bd);
  background:var(--bg);color:var(--mu);font-weight:800;font-size:.84rem;cursor:pointer;transition:all .14s;
}
.prof-btn:hover{border-color:var(--cy);color:var(--tx)}
.prof-btn.active{background:var(--cy-dk);border-color:var(--cy);color:var(--ice);box-shadow:0 0 0 1px rgba(56,189,248,.35)}
.prof-btn.rate.active{background:var(--pu-dk);border-color:var(--pu);color:var(--pu);box-shadow:0 0 0 1px rgba(167,139,250,.35)}
.uart-tbl{width:100%;border-collapse:collapse;font-size:.82rem}
.uart-tbl th{text-align:left;font-size:.7rem;text-transform:uppercase;letter-spacing:.05em;color:var(--mu);padding:6px 8px;border-bottom:1px solid var(--bd)}
.uart-tbl td{padding:7px 8px;border-bottom:1px solid rgba(30,45,66,.55);vertical-align:middle}
.uart-tbl tr:last-child td{border-bottom:none}
@media (max-width:600px){
  .sat-tbl th,.sat-tbl td{padding:6px 5px;font-size:.76rem}
  .gnss-pill{min-width:42px;padding:2px 5px;font-size:.66rem}
  .snr-cell{min-width:95px;gap:5px}
  .snr-val{min-width:36px;font-size:.72rem}
  .wx-fc-grid{grid-template-columns:repeat(2,minmax(0,1fr))}
}

/* Desktop Footer Status Bar */
.statusbar{
  position:sticky;bottom:0;z-index:35;height:var(--footer-h);
  background:#090D14;border-top:1px solid var(--bd);
  display:flex;align-items:center;justify-content:space-between;
  padding:0 16px;font-size:.74rem;color:var(--mu);gap:14px;overflow:hidden;
}
.sb-group{display:flex;align-items:center;gap:14px;white-space:nowrap}
.sb-item b{color:var(--tx);font-weight:700}

/* Mobile Bottom Navigation */
.bnav{display:none}

/* Toast Notification */
.toast{
  position:fixed;right:16px;bottom:42px;z-index:90;max-width:340px;
  background:var(--header);border:1px solid var(--cy);color:var(--tx);
  padding:11px 14px;border-radius:10px;font-size:.84rem;font-weight:600;
  box-shadow:0 8px 28px rgba(0,0,0,.6);opacity:0;pointer-events:none;
  transform:translateY(10px);transition:opacity .2s,transform .2s;
}
.toast.show{opacity:1;transform:none}
.toast.ok{border-color:var(--gn);background:var(--gn-dk);color:#DCFCE7}
.toast.err{border-color:var(--rd);background:var(--rd-dk);color:#FEE2E2}

code{background:var(--bg);padding:2px 6px;border-radius:5px;color:var(--cy);border:1px solid #1E293B;font-size:.84em}

/* ================= MOBILE VERSION (< 860px) ================= */
@media (max-width:859px){
  :root{--header-h:52px}
  .sidebar,.statusbar{display:none}
  .hide-mob{display:none!important}
  .mob-bot-card{display:flex}
  .topbar{padding:0 12px}
  .brand-sub{display:none}
  .top-status{gap:6px;min-width:0}
  #hdrFc span:last-child{max-width:105px;overflow:hidden;text-overflow:ellipsis;display:inline-block;vertical-align:bottom}
  .main{
    padding:12px 12px calc(var(--bnav-h) + env(safe-area-inset-bottom,0px) + 16px);
    max-width:100%;
  }
  .page-head{margin-bottom:12px;padding-bottom:9px}
  .page-head h1{font-size:1.1rem}
  .grid-2{grid-template-columns:1fr;gap:11px;margin-bottom:11px}
  .grid-4{grid-template-columns:repeat(2,minmax(0,1fr));gap:9px;margin-bottom:11px}
  .qa-grid{grid-template-columns:1fr;gap:9px}
  .qa-btn{flex-direction:row;align-items:center;justify-content:space-between;min-height:52px}
  .form-grid{grid-template-columns:1fr}
  .card{padding:13px;margin-bottom:11px}
  .btn,a.btn{min-height:44px;flex:1 1 auto}
  .btn.sm,a.btn.sm{min-height:36px;flex:0 0 auto}
  .subtabs{display:flex}

  /* Fixed App Bottom Tab Bar */
  .bnav{
    display:grid;grid-template-columns:repeat(6,1fr);
    position:fixed;left:0;right:0;bottom:0;z-index:50;
    height:calc(var(--bnav-h) + env(safe-area-inset-bottom,0px));
    padding-bottom:env(safe-area-inset-bottom,0px);
    background:var(--header);border-top:1px solid var(--bd);
  }
  .bnav-btn{
    display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;
    background:none;border:0;color:var(--mu);font-size:.62rem;font-weight:700;
    cursor:pointer;position:relative;padding:6px 1px;
  }
  .bnav-btn svg{width:20px;height:20px}
  .bnav-btn.active{color:var(--cy)}
  .bnav-btn.active::before{
    content:"";position:absolute;top:0;left:22%;right:22%;height:2.5px;
    background:var(--cy);border-radius:0 0 3px 3px;
  }
  .bnav-dot{
    position:absolute;top:7px;right:calc(50% - 15px);width:7px;height:7px;
    border-radius:50%;background:var(--gn);display:none;
  }
  .bnav-dot.show{display:block}
  .toast{left:12px;right:12px;bottom:calc(var(--bnav-h) + 12px);max-width:none}
}
</style>
</head>
<body>
<div class="app">

  <!-- TOP HEADER BAR -->
  <header class="topbar">
    <div class="brand">
      <div class="brand-logo" aria-hidden="true">
        <svg viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="2.3" stroke-linecap="round" stroke-linejoin="round">
          <rect x="4" y="6" width="16" height="12" rx="4"/>
          <rect x="7.5" y="9.5" width="3" height="5" rx="1.4" fill="currentColor" stroke="none"/>
          <rect x="13.5" y="9.5" width="3" height="5" rx="1.4" fill="currentColor" stroke="none"/>
        </svg>
      </div>
      <div class="brand-txt">
        <div class="brand-title">FIELD<span>BUDDY</span></div>
        <div class="brand-sub">FPV Field Station &middot; <span id="hdrFw">v-</span> &middot; BLE <code>FieldBuddy</code></div>
      </div>
    </div>

    <div class="top-status">
      <span id="hdrFc" class="chip warn"><span class="dot"></span><span>Kein FC</span></span>
      <span id="hdrTemp" class="chip hide-mob">-- &deg;C</span>
      <button id="hdrOtg" class="chip btn-chip hide-mob" onclick="toggleOtg()" title="5V OTG umschalten">5V OTG: AUS</button>
      <span id="hdrBat" class="chip">--%</span>
    </div>
  </header>

  <div class="shell">
    <!-- DESKTOP SIDEBAR -->
    <aside class="sidebar" aria-label="Navigation">

      <!-- Live FieldBuddy OLED Face -->
      <div class="bot-box" onclick="openEyesModal()" title="Klicken für Vollbild-Augen">
        <div class="bot-screen">
          <canvas id="eyesSide" width="320" height="240"></canvas>
        </div>
        <div class="bot-meta">
          <span id="sideMood" class="bot-mood">FieldBuddy bereit</span>
          <span id="sideBat">--%</span>
        </div>
      </div>

      <div class="nav-sec">Field Station</div>
      <button class="nav-item active" data-tab="bridge" onclick="goTab('bridge')">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="3" width="7" height="7" rx="1"/><rect x="14" y="3" width="7" height="7" rx="1"/><rect x="3" y="14" width="7" height="7" rx="1"/><rect x="14" y="14" width="7" height="7" rx="1"/></svg>
        <span>Bridge &amp; Übersicht</span>
      </button>
      <button class="nav-item" data-tab="diag" onclick="goTab('diag')">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M3 12h4l3-7 4 14 3-7h4"/></svg>
        <span>Quad-Diagnose</span>
        <span id="nbDiag" class="nav-badge">--</span>
      </button>
      <button class="nav-item" data-tab="gps" onclick="goTab('gps')">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="9"/><circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3"/></svg>
        <span>GPS Warm-Up</span>
        <span id="nbGps" class="nav-badge">AUS</span>
      </button>
      <button class="nav-item" data-tab="weather" onclick="goTab('weather')">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M17.5 19H9a7 7 0 1 1 6.71-9h1.79a4.5 4.5 0 1 1 0 9Z"/></svg>
        <span>Flugwetter</span>
        <span id="nbWx" class="nav-badge">--</span>
      </button>
      <button class="nav-item" data-tab="blackbox" onclick="goTab('blackbox')">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M4 19h16M4 15l4-5 4 3 4-6 4 4"/></svg>
        <span>Blackbox</span>
        <span id="nbBbl" class="nav-badge">--</span>
      </button>
      <button class="nav-item" data-tab="sd" onclick="goTab('sd')">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M6 2h9l5 5v15a1 1 0 0 1-1 1H6a1 1 0 0 1-1-1V3a1 1 0 0 1 1-1z"/><path d="M9 6v4M12 6v4M15 6v4"/></svg>
        <span>SD-Karte &amp; Logs</span>
        <span id="nbSd" class="nav-badge">--</span>
      </button>

      <div class="nav-sec">Konfiguration</div>
      <button class="nav-item" data-tab="settings" onclick="goTab('settings')">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09a1.65 1.65 0 0 0-1-1.51 1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09a1.65 1.65 0 0 0 1.51-1 1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9c.26.6.85 1 1.51 1H21a2 2 0 1 1 0 4h-.09c-.66 0-1.25.4-1.51 1z"/></svg>
        <span>Display &amp; System</span>
      </button>
      <button class="nav-item" data-tab="audio" onclick="goTab('audio')">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><path d="M15.54 8.46a5 5 0 0 1 0 7.07"/><path d="M19.07 4.93a10 10 0 0 1 0 14.14"/></svg>
        <span>Audio</span>
        <span id="nbAudio" class="nav-badge">--</span>
      </button>
      <button class="nav-item" data-tab="wifi" onclick="goTab('wifi')">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M1.42 9a16 16 0 0 1 21.16 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><line x1="12" y1="20" x2="12.01" y2="20"/></svg>
        <span>WLAN &amp; OTA Update</span>
      </button>

      <div class="sidebar-foot">
        <div>Web-UI: <code id="sideIp">-</code></div>
        <div>mDNS: <code>fieldbuddy.local</code></div>
      </div>
    </aside>

    <!-- MAIN CONTENT VIEWS -->
    <main class="main">

      <!-- ============== TAB 1: BRIDGE & DASHBOARD ============== -->
      <section id="view-bridge" class="view active">
        <div class="subtabs">
          <button class="subtab active" onclick="goTab('bridge')">Bridge &amp; Übersicht</button>
          <button class="subtab" onclick="goTab('diag')">Quad-Diagnose</button>
        </div>

        <div class="page-head">
          <div>
            <h1>Bridge &amp; Übersicht</h1>
            <p>Live-Telemetrie, Schnellaktionen &amp; Bluetooth-MSP-Bridge</p>
          </div>
          <span id="blePill" class="chip cy"><span class="dot"></span><span>BLE Bereit</span></span>
        </div>

        <!-- Mobile Live FieldBuddy Eyes Banner -->
        <div class="mob-bot-card" onclick="openEyesModal()">
          <div class="mob-bot-screen">
            <canvas id="eyesMob" width="320" height="240"></canvas>
          </div>
          <div class="mob-bot-info">
            <div class="mob-bot-title">FieldBuddy <span id="mobBatPill" class="chip">--%</span></div>
            <div id="mobMood" class="mob-bot-mood c-ice">Bereit</div>
            <div class="mob-bot-hint">Tippen für Vollbild-Augen</div>
          </div>
        </div>

        <div class="grid-4">
          <div class="kpi">
            <div class="kpi-lbl">FC Temperatur</div>
            <div id="kpiTemp" class="kpi-val c-mu">-- &deg;C</div>
            <div class="kpi-sub">Core-Sensor</div>
          </div>
          <div class="kpi">
            <div class="kpi-lbl">LiPo VBAT</div>
            <div id="kpiVbat" class="kpi-val c-mu">-- V</div>
            <div id="kpiCells" class="kpi-sub">Keine Zelle</div>
          </div>
          <div class="kpi">
            <div class="kpi-lbl">FC CPU / VTX</div>
            <div id="kpiCpu" class="kpi-val c-mu">--%</div>
            <div id="kpiVtx" class="kpi-sub">VTX: --</div>
          </div>
          <div class="kpi">
            <div class="kpi-lbl">GPS Satelliten</div>
            <div id="kpiSats" class="kpi-val c-mu">0</div>
            <div id="kpiGpsSub" class="kpi-sub">Warm-Up pausiert</div>
          </div>
        </div>

        <div class="card">
          <div class="card-h">Schnellaktionen <span class="subh">identisch zum CoreS3-Touchscreen</span></div>
          <div class="qa-grid">
            <button id="qaBind" class="qa-btn on-pu" onclick="triggerRxBind()">
              <span id="qaBindTop" class="qa-top">ELRS / CRSF / SPI</span>
              <span id="qaBindTxt" class="qa-main">ELRS Bind starten</span>
            </button>
            <button id="qaGps" class="qa-btn on-cy" onclick="goTab('gps')">
              <span class="qa-top">GPS Warm-Up</span>
              <span id="qaGpsTxt" class="qa-main">Öffnen</span>
            </button>
            <button id="qaOtg" class="qa-btn" onclick="toggleOtg()">
              <span class="qa-top">5V USB-C OTG</span>
              <span id="qaOtgTxt" class="qa-main">AUS</span>
            </button>
          </div>
        </div>

        <div class="grid-2">
          <div class="card">
            <div class="card-h">Flight Controller (USB-OTG)</div>
            <div class="kv"><span class="k">Status</span><span id="fcStatus" class="v c-am">-</span></div>
            <div class="kv"><span class="k">Target</span><span id="fcTarget" class="v">-</span></div>
            <div class="kv"><span class="k">MCU Chip</span><span id="fcMcu" class="v">-</span></div>
            <div class="kv"><span class="k">FC Firmware</span><span id="fcVer" class="v">-</span></div>
            <div class="kv"><span class="k">USB RX / TX</span><span id="rxtx" class="v">0 B / 0 B</span></div>
          </div>

          <div class="card">
            <div class="card-h">FieldBuddy System &amp; Funk</div>
            <div class="kv"><span class="k">Bluetooth BLE</span><span id="bleState" class="v c-cy">-</span></div>
            <div class="kv"><span class="k">Wi-Fi Modus</span><span id="wifiInfo" class="v">-</span></div>
            <div class="kv"><span class="k">FieldBuddy Akku</span><span id="batVal" class="v">-</span></div>
            <div class="kv"><span class="k">5V OTG Ausgang</span><span id="otgState" class="v">-</span></div>
            <div class="kv"><span class="k">MicroSD</span><span id="sdSummary" class="v">-</span></div>
          </div>
        </div>
      </section>

      <!-- ============== TAB 1B: QUAD-DIAGNOSE (MSP PRE-FLIGHT) ============== -->
      <section id="view-diag" class="view">
        <div class="subtabs">
          <button class="subtab" onclick="goTab('bridge')">Bridge &amp; Übersicht</button>
          <button class="subtab active" onclick="goTab('diag')">Quad-Diagnose</button>
        </div>

        <div class="page-head">
          <div>
            <h1>Quad-Diagnose &amp; Pre-Flight Check</h1>
            <p>100 % sicher mit montierten Props &ndash; Arming-Blocker, RC-Schalter, Crash-Check, Acc-Kalibrierung, Profile &amp; UARTs</p>
          </div>
          <span id="dgAmpelBadge" class="chip">Kein FC</span>
        </div>

        <!-- 1. PRE-FLIGHT AMPEL & ARMING-BLOCKER -->
        <div class="card">
          <div class="card-h">1. Pre-Flight Ampel &amp; Arming-Blocker <span id="dgFcMeta" class="subh">Warte auf FC...</span></div>
          <div style="font-size:.76rem;color:var(--mu);font-weight:700;text-transform:uppercase;letter-spacing:.04em">Arming-Status</div>
          <div id="dgBlockerPills" class="dg-pill-list">
            <span class="dg-pill">Lese Status...</span>
          </div>
          <div class="grid-4" style="margin-top:12px;margin-bottom:0">
            <div class="kpi">
              <div class="kpi-lbl">Sensoren</div>
              <div id="dgSens" class="kpi-val c-mu" style="font-size:1rem">--</div>
              <div id="dgSensSub" class="kpi-sub">Gyro / Acc / Baro / GPS</div>
            </div>
            <div class="kpi">
              <div class="kpi-lbl">Akku / Ruhestrom</div>
              <div id="dgBat" class="kpi-val c-mu" style="font-size:1.15rem">-- V</div>
              <div id="dgBatSub" class="kpi-sub">-- A &middot; -- mAh</div>
            </div>
            <div class="kpi">
              <div class="kpi-lbl">VTX Status</div>
              <div id="dgVtx" class="kpi-val c-mu" style="font-size:1.15rem">--</div>
              <div id="dgVtxSub" class="kpi-sub">Band / Power / Pit</div>
            </div>
            <div class="kpi">
              <div class="kpi-lbl">Blackbox Flash</div>
              <div id="dgFlash" class="kpi-val c-mu" style="font-size:1.15rem">--%</div>
              <div id="dgFlashSub" class="kpi-sub">Speicherbelegung</div>
            </div>
          </div>
        </div>

        <!-- 2. LIVE RC & BETAFLIGHT MODI + 3/4. CRASH-CHECK & ACC-KALIBRIERUNG -->
        <div class="grid-2">
          <div class="card">
            <div class="card-h">2. Live Empf&auml;nger &amp; Modi <span id="dgRssiTxt" class="subh">RSSI: --</span></div>
            <div style="font-size:.74rem;color:var(--mu);font-weight:700;text-transform:uppercase;letter-spacing:.04em">Aktive Betaflight-Modi (Schalter testen)</div>
            <div id="dgModePills" class="dg-pill-list" style="margin-bottom:12px">
              <span class="dg-pill">Keine aktiven Modi</span>
            </div>
            <div id="dgRcList" class="rc-list">
              <div class="c-mu" style="font-size:.82rem">Warte auf RC-Kan&auml;le (<code>MSP_RC</code>)...</div>
            </div>
          </div>

          <div class="card">
            <div class="card-h">3 &amp; 4. Crash-Check (Lage / Gyro) &amp; Acc-Kalibrierung <span id="dgGyroBadge" class="chip" style="font-size:.7rem">--</span></div>
            <div class="horiz-wrap">
              <canvas id="diagHoriz" class="horiz-cv" width="170" height="132"></canvas>
              <div style="flex:1;min-width:140px">
                <div class="kv"><span class="k">Roll / Pitch</span><span id="dgAttRP" class="v">--&deg; / --&deg;</span></div>
                <div class="kv"><span class="k">Yaw (Kurs)</span><span id="dgAttY" class="v">--&deg;</span></div>
                <div class="kv"><span class="k">Gyro (X/Y/Z)</span><span id="dgGyroXYZ" class="v" style="font-family:ui-monospace,Consolas,monospace;font-size:.78rem">--</span></div>
                <div class="kv"><span class="k">Gyro-Ruhe (Spread)</span><span id="dgGyroSpread" class="v">--</span></div>
              </div>
            </div>
            <div class="actions" style="margin-top:12px;padding-top:10px;border-top:1px solid var(--bd);justify-content:space-between;align-items:center">
              <span style="font-size:.76rem;color:var(--mu)">Quad eben &amp; still hinstellen</span>
              <button id="btnCalAcc" class="btn cy" onclick="diagCalAcc()">Acc kalibrieren</button>
            </div>
          </div>
        </div>

        <!-- 5. PID- & RATE-PROFIL + 6. UART- & SETUP-ÜBERSICHT -->
        <div class="grid-2">
          <div class="card">
            <div class="card-h">5. Aktives PID- &amp; Rate-Profil <span class="subh">1-Tipp Wechsel (speichert ohne Reboot)</span></div>
            <div style="font-size:.76rem;color:var(--mu);font-weight:700;text-transform:uppercase;letter-spacing:.04em">PID-Profil</div>
            <div class="prof-row" style="margin-bottom:12px">
              <button class="prof-btn" data-pid="0" onclick="diagSetProfile('pid',0)">PID 1</button>
              <button class="prof-btn" data-pid="1" onclick="diagSetProfile('pid',1)">PID 2</button>
              <button class="prof-btn" data-pid="2" onclick="diagSetProfile('pid',2)">PID 3</button>
            </div>
            <div style="font-size:.76rem;color:var(--mu);font-weight:700;text-transform:uppercase;letter-spacing:.04em">Rate-Profil</div>
            <div class="prof-row">
              <button class="prof-btn rate" data-rate="0" onclick="diagSetProfile('rate',0)">Rate 1</button>
              <button class="prof-btn rate" data-rate="1" onclick="diagSetProfile('rate',1)">Rate 2</button>
              <button class="prof-btn rate" data-rate="2" onclick="diagSetProfile('rate',2)">Rate 3</button>
              <button class="prof-btn rate" data-rate="3" onclick="diagSetProfile('rate',3)">Rate 4</button>
            </div>
          </div>

          <div class="card">
            <div class="card-h">6. UART- &amp; Setup-&Uuml;bersicht <span id="dgLoopMeta" class="subh">--</span></div>
            <div id="dgSetupPills" class="dg-pill-list" style="margin-bottom:10px">
              <span class="dg-pill">Warte auf FC-Setup...</span>
            </div>
            <div class="sat-tbl-wrap">
              <table class="uart-tbl">
                <thead>
                  <tr><th>Port</th><th>Belegte Funktionen</th></tr>
                </thead>
                <tbody id="dgUartBody">
                  <tr><td colspan="2" class="sat-empty">Warte auf UART-Konfiguration...</td></tr>
                </tbody>
              </table>
            </div>
          </div>
        </div>
      </section>

      <!-- ============== TAB 2: GPS WARM-UP ============== -->
      <section id="view-gps" class="view">
        <div class="page-head">
          <div>
            <h1>GPS Warm-Up &amp; Satelliten</h1>
            <p>Satelliten vor dem Flug vorwärmen &amp; Signalstärken (C/N0) wie in Betaflight prüfen</p>
          </div>
          <span id="gpsFixBadge" class="chip">Pausiert</span>
        </div>

        <div class="grid-2">
          <div class="card">
            <div class="card-h">Satelliten &amp; Empfang</div>
            <div class="gps-hero">
              <div class="gps-big"><span id="gpsSatsBig">0</span><small>SATS</small></div>
              <div style="text-align:right">
                <div style="font-size:.76rem;color:var(--mu)">MAX GESEHEN</div>
                <div id="gpsMaxBig" style="font-size:1.3rem;font-weight:800;color:var(--ice)">0</div>
              </div>
            </div>
            <div class="pbar-wrap">
              <div class="pbar-lbl"><span>Lock-Fortschritt (Ziel: 12 Sats)</span><span id="gpsPctLbl">0 / 12</span></div>
              <div class="pbar-bg"><div id="gpsBar" class="pbar-fill cy"></div></div>
            </div>
            <div id="gpsConstStrip" class="sat-chips"></div>
            <div class="actions">
              <button id="btnGpsToggle" class="btn gn" onclick="gpsToggle()">Warm-Up starten</button>
              <button id="btnGpsOtg" class="btn" onclick="toggleOtg()">5V OTG umschalten</button>
            </div>
          </div>

          <div class="card">
            <div class="card-h">GPS Telemetrie &amp; Position</div>
            <div class="kv"><span class="k">Fix Status</span><span id="gpsFixTxt" class="v">-</span></div>
            <div class="kv"><span class="k">Position (Lat / Lon)</span><span id="gpsPos" class="v" style="font-family:ui-monospace,Consolas,monospace;font-size:.8rem">--</span></div>
            <div class="kv"><span class="k">HDOP Genauigkeit</span><span id="gpsHdop" class="v">--</span></div>
            <div class="kv"><span class="k">Höhe (ab 3D Fix)</span><span id="gpsAlt" class="v">--</span></div>
            <div class="kv"><span class="k">Speed / Kurs</span><span id="gpsSpd" class="v">--</span></div>
            <div class="kv"><span class="k">Pakete / Fehler / TO</span><span id="gpsPkt" class="v">0</span></div>
            <div class="kv"><span class="k">Warm-Up Laufzeit</span><span id="gpsTime" class="v">00:00</span></div>
            <div class="kv"><span class="k">FC Temperatur</span><span id="gpsFcTemp" class="v">-- &deg;C</span></div>
          </div>
        </div>

        <div class="card">
          <div class="card-h">
            <span>Satelliten-Signalstärke (GNSS / C/N0)</span>
            <span style="display:flex;gap:6px;align-items:center;flex-wrap:wrap">
              <span id="gpsAvgSnr" class="chip" style="font-size:.72rem">&Oslash; -- dBHz</span>
              <span id="gpsSatCountBadge" class="chip cy" style="font-size:.72rem">0 sichtbar</span>
            </span>
          </div>
          <div class="sat-tbl-wrap">
            <table class="sat-tbl">
              <thead>
                <tr>
                  <th>GNSS</th>
                  <th>Sat ID</th>
                  <th>Signalstärke (dBHz)</th>
                  <th>Status</th>
                </tr>
              </thead>
              <tbody id="gpsSatBody">
                <tr><td colspan="4" class="sat-empty">Öffne diesen Tab bei verbundenem FC, um die Satelliten-Liste live zu laden.</td></tr>
              </tbody>
            </table>
          </div>
        </div>
      </section>

      <!-- ============== TAB 2B: FLUGWETTER ============== -->
      <section id="view-weather" class="view">
        <div class="page-head">
          <div>
            <h1>Flugwetter (Open-Meteo)</h1>
            <p>Wind, B&ouml;en &amp; Regen f&uuml;r deine FPV-Session &ndash; automatischer Abruf alle 20 Min. im WLAN mit Internet</p>
          </div>
          <span id="wxRateBadge" class="chip">--</span>
        </div>

        <div class="card">
          <div class="card-h">Aktuelles Flugwetter <span id="wxAgeTxt" class="subh">Noch keine Daten</span></div>
          <div class="wx-hero">
            <div class="wx-main">
              <div id="wxIcon" class="wx-ico">&#9729;&#65039;</div>
              <div>
                <div id="wxTempBig" class="wx-temp">-- &deg;C</div>
                <div id="wxLocTitle" class="wx-loc">Kein Standort gesetzt</div>
                <div id="wxCondTxt" style="font-size:.8rem;color:var(--mu);margin-top:2px">Lege unten deinen Flugspot fest</div>
              </div>
            </div>
            <div class="actions" style="margin-top:0">
              <button id="btnWxRefresh" class="btn cy" onclick="refreshWeatherNow()">Jetzt aktualisieren</button>
            </div>
          </div>
        </div>

        <div class="grid-4">
          <div class="kpi">
            <div class="kpi-lbl">Wind</div>
            <div id="wxWind" class="kpi-val c-mu">-- km/h</div>
            <div id="wxDir" class="kpi-sub">Richtung: --</div>
          </div>
          <div class="kpi">
            <div class="kpi-lbl">Windb&ouml;en</div>
            <div id="wxGust" class="kpi-val c-mu">-- km/h</div>
            <div class="kpi-sub">Spitzenb&ouml;en</div>
          </div>
          <div class="kpi">
            <div class="kpi-lbl">Regen</div>
            <div id="wxRain" class="kpi-val c-mu">--%</div>
            <div id="wxPrecip" class="kpi-sub">0.0 mm/h</div>
          </div>
          <div class="kpi">
            <div class="kpi-lbl">Luftfeuchte</div>
            <div id="wxHum" class="kpi-val c-mu">--%</div>
            <div id="wxNetHint" class="kpi-sub">Open-Meteo</div>
          </div>
        </div>

        <div class="card">
          <div class="card-h">4-Stunden Vorschau</div>
          <div id="wxHourly" class="wx-fc-grid">
            <div class="c-mu" style="font-size:.84rem;grid-column:1/-1">Warte auf Wetterdaten...</div>
          </div>
        </div>

        <div class="card">
          <div class="card-h">Standort an FieldBuddy senden <span class="subh">wird dauerhaft im Ger&auml;t gespeichert</span></div>
          <div class="form-grid" style="margin-bottom:10px">
            <div class="field">
              <label>Ort oder PLZ suchen (im WLAN mit Internet)</label>
              <input type="text" id="wxSearchQ" placeholder="z. B. Berlin, M&uuml;nchen, 10115" onkeydown="if(event.key==='Enter')searchWeatherLoc()">
            </div>
            <div class="field" style="display:flex;align-items:flex-end">
              <button class="btn cy" style="width:100%" onclick="searchWeatherLoc()">Ort suchen</button>
            </div>
          </div>
          <div id="wxSearchStatus" style="font-size:.8rem;color:var(--mu);margin-bottom:6px"></div>
          <div id="wxSearchResults" data-raw class="net-list" style="margin-top:0;margin-bottom:12px"></div>

          <div class="form-grid" style="padding-top:10px;border-top:1px solid var(--bd)">
            <div class="field">
              <label>Ortsname (Anzeige)</label>
              <input type="text" id="wxName" maxlength="32" placeholder="z. B. Flugwiese Nord">
            </div>
            <div class="field">
              <label>Breitengrad (Latitude)</label>
              <input type="text" id="wxLat" placeholder="z. B. 52.5200">
            </div>
            <div class="field">
              <label>L&auml;ngengrad (Longitude)</label>
              <input type="text" id="wxLon" placeholder="z. B. 13.4050">
            </div>
            <div class="field" style="display:flex;align-items:flex-end">
              <button class="btn gn" style="width:100%" onclick="saveWeatherLoc()">Standort speichern</button>
            </div>
          </div>

          <div class="actions">
            <button class="btn pu" onclick="useQuadGpsLoc()">Vom Quad-GPS &uuml;bernehmen</button>
            <button class="btn" onclick="useBrowserLoc()">Browser-Standort nutzen</button>
          </div>
        </div>
      </section>

      <!-- ============== TAB 3: BLACKBOX ============== -->
      <section id="view-blackbox" class="view">
        <div class="page-head">
          <div>
            <h1>Blackbox &rarr; MicroSD</h1>
            <p>FC Dataflash direkt auf die MicroSD sichern (Dateiname mit Nummer, Datum und Quad-Name, überschreibt nie)</p>
          </div>
          <span id="bblTempBadge" class="chip">FC Temp: -- &deg;C</span>
        </div>

        <div class="card">
          <div class="card-h">FC Dataflash Speicher <span id="flashInfo" class="subh">-</span></div>
          <div class="pbar-wrap">
            <div class="pbar-lbl"><span id="bblMsg">Bereit</span><span id="bblPctTxt">0%</span></div>
            <div class="pbar-bg"><div id="bblBar" class="pbar-fill"></div></div>
          </div>
          <div class="actions">
            <button id="btnBblDl" class="btn gn" onclick="bblDownload()">Auf SD herunterladen</button>
            <button id="btnBblCancel" class="btn rd" onclick="bblCancel()" style="display:none">Abbrechen</button>
            <button id="btnBblDlErase" class="btn cy" onclick="bblDownload(true)">Sichern &amp; leeren</button>
            <button id="btnBblErase" class="btn am" onclick="bblErase()">FC Dataflash leeren</button>
          </div>
        </div>

        <div class="card">
          <div class="card-h">Gespeicherte Blackbox-Dateien (.BBL) <button class="btn sm" onclick="loadSdFiles()">Aktualisieren</button></div>
          <div id="bblFileList" class="flist"><div class="c-mu" style="font-size:.84rem">Lade Dateien...</div></div>
        </div>
      </section>

      <!-- ============== TAB 4: SD-KARTE & LOGS ============== -->
      <section id="view-sd" class="view">
        <div class="page-head">
          <div>
            <h1>MicroSD-Karte &amp; Debug-Logs</h1>
            <p>Speicherverwaltung, FAT32-Formatierung und Datei-Download</p>
          </div>
          <span id="sdBadge" class="chip">--</span>
        </div>

        <div class="card">
          <div class="card-h">SD-Status &amp; Aktionen</div>
          <p id="sdHint" style="margin:0 0 10px;color:var(--mu);font-size:.86rem">Lade SD-Status...</p>
          <div class="actions" style="margin-top:0">
            <button class="btn cy" onclick="sdRemount()">SD neu erkennen</button>
            <button class="btn" onclick="loadSdFiles()">Liste aktualisieren</button>
            <button class="btn am" onclick="clearDebugLog()">Debug-Log leeren</button>
            <button class="btn rd" onclick="sdFormat()">Als FAT32 formatieren</button>
          </div>
        </div>

        <div class="card">
          <div class="card-h">
            <span>Live Debug-Log (RAM &amp; Diagnose)</span>
            <span style="display:flex;gap:6px">
              <button class="btn sm cy" onclick="loadRecentLogs()">Aktualisieren</button>
              <button class="btn sm" onclick="copyRecentLogs()">Kopieren</button>
            </span>
          </div>
          <p style="margin:0 0 8px;color:var(--mu);font-size:.78rem">
            Zeigt die letzten ~6 KB Diagnose-Logs direkt aus dem RAM (BLE-Trenngr&uuml;nde, MSP-Spur, USB-Fehler, VBUS/Heap, Loop-Stalls) &ndash; funktioniert auch ohne SD-Karte.
          </p>
          <pre id="liveLogBox" class="log-box">Lade Diagnose-Log...</pre>
        </div>

        <div class="card">
          <div class="card-h">Alle Dateien (/blackbox &amp; /logs)</div>
          <div id="sdFileList" class="flist"><div class="c-mu" style="font-size:.84rem">Lade Dateiliste...</div></div>
        </div>
      </section>

      <!-- ============== TAB 5: DISPLAY & SYSTEM ============== -->
      <section id="view-settings" class="view">
        <div class="subtabs">
          <button class="subtab active" onclick="goTab('settings')">Display &amp; System</button>
          <button class="subtab" onclick="goTab('audio')">Audio</button>
          <button class="subtab" onclick="goTab('wifi')">WLAN &amp; OTA</button>
        </div>

        <div class="page-head">
          <div>
            <h1>Display &amp; System</h1>
            <p>Synchronisiert in Echtzeit mit dem FieldBuddy-Touchscreen (gespeichert im NVS)</p>
          </div>
        </div>

        <div class="card">
          <div class="card-h">
            <span>Ger&auml;te-Auslastung (CoreS3 / ESP32-S3)</span>
            <span id="devBadge" class="chip cy">240 MHz &middot; 00:00:00</span>
          </div>
          <div class="dev-grid">
            <div class="dev-stat">
              <div class="dev-stat-top"><span class="dev-stat-lbl">CPU / Loop-Last</span><span id="devCpuVal" class="dev-stat-val c-cy">--%</span></div>
              <div class="pbar-bg" style="height:9px"><div id="devCpuBar" class="pbar-fill cy"></div></div>
              <div id="devCpuSub" class="dev-stat-sub">Takt -- MHz &middot; Max-Loop -- ms &middot; -- Hz</div>
            </div>
            <div class="dev-stat">
              <div class="dev-stat-top"><span class="dev-stat-lbl">Interner RAM (Heap)</span><span id="devRamVal" class="dev-stat-val c-cy">--%</span></div>
              <div class="pbar-bg" style="height:9px"><div id="devRamBar" class="pbar-fill cy"></div></div>
              <div id="devRamSub" class="dev-stat-sub">-- / -- KB belegt &middot; Min frei: -- KB</div>
            </div>
            <div class="dev-stat">
              <div class="dev-stat-top"><span class="dev-stat-lbl">PSRAM (Extern)</span><span id="devPsramVal" class="dev-stat-val c-pu">--%</span></div>
              <div class="pbar-bg" style="height:9px"><div id="devPsramBar" class="pbar-fill pu"></div></div>
              <div id="devPsramSub" class="dev-stat-sub">-- / -- MB belegt</div>
            </div>
            <div class="dev-stat">
              <div class="dev-stat-top"><span class="dev-stat-lbl">Flash (App-Slot)</span><span id="devFlashVal" class="dev-stat-val c-ok">--%</span></div>
              <div class="pbar-bg" style="height:9px"><div id="devFlashBar" class="pbar-fill"></div></div>
              <div id="devFlashSub" class="dev-stat-sub">-- / -- MB belegt</div>
            </div>
          </div>
          <div class="dev-mini-grid">
            <div class="dev-mini"><div class="k">ESP32-S3 Temp</div><div id="devTempVal" class="v c-ok">-- &deg;C</div></div>
            <div class="dev-mini"><div class="k">CoreS3 Akku (VBAT)</div><div id="devVbatVal" class="v c-ok">-- V</div></div>
            <div class="dev-mini"><div class="k">USB / VBUS</div><div id="devVbusVal" class="v c-mu">-- V</div></div>
            <div class="dev-mini"><div class="k">WLAN-Signal</div><div id="devRssiVal" class="v c-cy">--</div></div>
          </div>
        </div>

        <div class="grid-2">
          <div class="card">
            <div class="card-h">Telemetrie-Leiste am FieldBuddy</div>
            <div class="sw-list">
              <div id="sw-showFcTemp" class="sw-row" onclick="toggleTelem('showFcTemp')">
                <div><div class="sw-lbl">FC Temperatur (&deg;C)</div><div class="sw-desc">Farbcodierte Core-Temperatur</div></div>
                <div class="switch"></div>
              </div>
              <div id="sw-showVbat" class="sw-row" onclick="toggleTelem('showVbat')">
                <div><div class="sw-lbl">LiPo Spannung (VBAT)</div><div class="sw-desc">Gesamtspannung &amp; Zellwarnung</div></div>
                <div class="switch"></div>
              </div>
              <div id="sw-showCpuLoad" class="sw-row" onclick="toggleTelem('showCpuLoad')">
                <div><div class="sw-lbl">FC CPU-Last (%)</div><div class="sw-desc">Prozessorauslastung des FC</div></div>
                <div class="switch"></div>
              </div>
              <div id="sw-showVtxInfo" class="sw-row" onclick="toggleTelem('showVtxInfo')">
                <div><div class="sw-lbl">VTX Band / Power</div><div class="sw-desc">SmartAudio / MSP VTX Info</div></div>
                <div class="switch"></div>
              </div>
              <div id="sw-showTraffic" class="sw-row" onclick="toggleTelem('showTraffic')">
                <div><div class="sw-lbl">RX / TX Traffic</div><div class="sw-desc">Live-Datenzähler (Reset bei Trennung)</div></div>
                <div class="switch"></div>
              </div>
            </div>
          </div>

          <div class="card">
            <div class="card-h">Geräte-Einstellungen</div>
            <div class="form-grid">
              <div class="field">
                <label>Sprache / Language</label>
                <select id="selLang" onchange="saveSys()">
                  <option value="0">Deutsch</option>
                  <option value="1">English</option>
                  <option value="2">Español</option>
                  <option value="3">中文</option>
                </select>
              </div>
              <div class="field">
                <label>Schlummermodus (Sparmodus)</label>
                <select id="selSleep" onchange="saveSys()">
                  <option value="0">AUS / OFF</option>
                  <option value="3">3 Minuten</option>
                  <option value="5">5 Minuten</option>
                  <option value="10">10 Minuten</option>
                </select>
              </div>
              <div class="field">
                <label>Display-Helligkeit</label>
                <select id="selBright" onchange="saveSys()">
                  <option value="80">Niedrig</option>
                  <option value="160">Mittel</option>
                  <option value="230">Hell</option>
                </select>
              </div>
              <div class="field">
                <label>Display-Rotation</label>
                <select id="selFlip" onchange="saveSys()">
                  <option value="0">0&deg; (Normal)</option>
                  <option value="1">180&deg; (Kopfüber)</option>
                </select>
              </div>
              <div class="field">
                <label>GPS Ziel-Satelliten</label>
                <select id="selGpsTarget" onchange="saveSys()">
                  <option value="8">8 Satelliten</option>
                  <option value="10">10 Satelliten</option>
                  <option value="12">12 Satelliten</option>
                  <option value="16">16 Satelliten</option>
                </select>
              </div>
              <div class="field">
                <label>SD Debug-Logging</label>
                <select id="selSdLog" onchange="saveSys()">
                  <option value="1">AN / ON</option>
                  <option value="0">AUS / OFF</option>
                </select>
              </div>
            </div>
            <div class="sw-list" style="margin-top:10px">
              <div id="sw-otgAutoOff" class="sw-row" onclick="toggleSysBool('otgAutoOff')">
                <div><div class="sw-lbl">5V OTG Auto-Aus beim Abstecken</div><div class="sw-desc">Schaltet 5V OTG automatisch ab, sobald der FC getrennt wird</div></div>
                <div class="switch"></div>
              </div>
              <div id="sw-pauseWifiOnBle" class="sw-row" onclick="toggleSysBool('pauseWifiOnBle')">
                <div><div class="sw-lbl">Wi-Fi w&auml;hrend BLE-Session pausieren</div><div class="sw-desc">Verhindert 2,4-GHz-Funkkollisionen in Betaflight &ndash; schaltet Wi-Fi nach dem Trennen sofort wieder ein</div></div>
                <div class="switch"></div>
              </div>
            </div>
            <div class="actions" style="margin-top:14px;padding-top:12px;border-top:1px solid var(--bd);justify-content:space-between;align-items:center">
              <span style="font-size:.76rem;color:var(--mu)">Oder seitlichen Power-Knopf ~1 s halten</span>
              <button class="btn rd" onclick="powerOffDevice()">FieldBuddy ausschalten</button>
            </div>
          </div>
        </div>

        <div class="card">
          <div class="card-h">Augen &amp; Verhalten <span class="subh">Design, Farbe, Symbole &amp; Animationen (klicke links auf die Augen f&uuml;r Emotionen)</span></div>
          <div class="form-grid">
            <div class="field">
              <label>Augen-Design</label>
              <select id="selEyeStyle" onchange="saveSys()">
                <option value="0">Glatt (Klassisch)</option>
                <option value="1">LED-Matrix (Eckig)</option>
                <option value="2">Analog-FPV (CRT-Scanlines)</option>
                <option value="3">Neon-Outline (Cyber-Holo)</option>
                <option value="4">FPV-Optik (Kamera-HUD)</option>
                <option value="5">Lebendige Pupillen (WALL-E)</option>
                <option value="6">Dot-Matrix (Runde Punkte)</option>
              </select>
            </div>
            <div class="field">
              <label>Standard-Augenfarbe</label>
              <select id="selEyeColor" onchange="saveSys()">
                <option value="0">Eisblau (Standard)</option>
                <option value="1">Neon-Gr&uuml;n</option>
                <option value="2">Cyber-Lila</option>
                <option value="3">Amber-Orange</option>
                <option value="4">Hot-Pink</option>
                <option value="5">Reinwei&szlig;</option>
              </select>
            </div>
            <div class="field">
              <label>Augen Idle-Timer</label>
              <select id="selIdle" onchange="saveSys()">
                <option value="0">AUS / OFF</option>
                <option value="10">10 Sekunden</option>
                <option value="30">30 Sekunden</option>
                <option value="60">60 Sekunden</option>
              </select>
            </div>
            <div class="field">
              <label>Animations-Tempo</label>
              <select id="selEyeSpeed" onchange="saveSys()">
                <option value="0">Ruhig (Schreibtisch)</option>
                <option value="1">Normal</option>
                <option value="2">Lebhaft</option>
              </select>
            </div>
            <div class="field">
              <label>Emotions-Dauer (Vollbild-Buttons)</label>
              <select id="selEmoteDur" onchange="saveSys()">
                <option value="6">6 Sekunden</option>
                <option value="15">15 Sekunden</option>
                <option value="30">30 Sekunden</option>
                <option value="0">Dauerhaft (bis Auto / Touch)</option>
              </select>
            </div>
            <div class="field">
              <label>Akku-% im Idle-Gesicht</label>
              <select id="selIdleBat" onchange="saveSys()">
                <option value="0">Nur bei &le; 5 %</option>
                <option value="1">Immer anzeigen</option>
                <option value="2">Ausblenden</option>
              </select>
            </div>
          </div>
          <div class="sw-list" style="margin-top:12px">
            <div id="sw-showWifi" class="sw-row" onclick="toggleSysBool('showWifi')">
              <div><div class="sw-lbl">WLAN-Symbol im Gesicht</div><div class="sw-desc">Zeigt die farbcodierten Funkwellen &uuml;ber den Augen bei aktivem WLAN</div></div>
              <div class="switch"></div>
            </div>
            <div id="sw-weatherEyes" class="sw-row" onclick="toggleSysBool('weatherEyes')">
              <div><div class="sw-lbl">Wetter-Effekte im Gesicht</div><div class="sw-desc">Sonnenbrille bei Sonne, Regentropfen, Gewitter, Schnee oder Windstreifen im Idle</div></div>
              <div class="switch"></div>
            </div>
            <div id="sw-batMood" class="sw-row" onclick="toggleSysBool('batMood')">
              <div><div class="sw-lbl">Akku- &amp; Lade-Stimmung</div><div class="sw-desc">Wechselt Farbe &amp; Ausdruck automatisch beim Laden (Gr&uuml;n) und wenig Akku (Gelb/Rot)</div></div>
              <div class="switch"></div>
            </div>
            <div id="sw-bootAnim" class="sw-row" onclick="toggleSysBool('bootAnim')">
              <div><div class="sw-lbl">Boot- &amp; Ausschalt-Animationen</div><div class="sw-desc">Zwinkern beim Einschalten und m&uuml;des Einschlafen beim Ausschalten</div></div>
              <div class="switch"></div>
            </div>
          </div>
        </div>
      </section>

      <!-- ============== TAB 5B: AUDIO & TÖNE ============== -->
      <section id="view-audio" class="view">
        <div class="subtabs">
          <button class="subtab" onclick="goTab('settings')">Display &amp; System</button>
          <button class="subtab active" onclick="goTab('audio')">Audio</button>
          <button class="subtab" onclick="goTab('wifi')">WLAN &amp; OTA</button>
        </div>

        <div class="page-head">
          <div>
            <h1>Audio</h1>
            <p>1-W-Lautsprecher des CoreS3 SE (AW88298) &ndash; Feld-Signalt&ouml;ne, Buddy-Stimme &amp; Touch-Klicks</p>
          </div>
          <span id="audVolBadge" class="chip ok">Mittel</span>
        </div>

        <div class="grid-2">
          <div class="card">
            <div class="card-h">Lautst&auml;rke &amp; Kategorien</div>
            <div style="font-size:.76rem;color:var(--mu);font-weight:700;text-transform:uppercase;letter-spacing:.04em;margin-bottom:8px">Master-Lautst&auml;rke</div>
            <div class="prof-row" id="audVolBtns" style="grid-template-columns:repeat(4,1fr);margin-bottom:14px">
              <button class="prof-btn" data-vol="0" onclick="setSoundVol(0)">Stumm</button>
              <button class="prof-btn" data-vol="1" onclick="setSoundVol(1)">Leise</button>
              <button class="prof-btn active" data-vol="2" onclick="setSoundVol(2)">Mittel</button>
              <button class="prof-btn" data-vol="3" onclick="setSoundVol(3)">Laut</button>
            </div>
            <input type="hidden" id="hidSoundVol" value="2">

            <div class="sw-list">
              <div id="sw-soundSig" class="sw-row on" onclick="toggleSysBool('soundSig')">
                <div>
                  <div class="sw-lbl">Feld-Signalt&ouml;ne</div>
                  <div class="sw-desc">GPS 3D-Fix &amp; Ziel-Sats, ELRS Bind, Blackbox fertig, ACC-Kalibrierung, PID/Rate-Pips, FC/BLE, OTG-Schutz &amp; Akku &le; 5 %</div>
                </div>
                <div class="switch"></div>
              </div>
              <div id="sw-soundBud" class="sw-row on" onclick="toggleSysBool('soundBud')">
                <div>
                  <div class="sw-lbl">Buddy-Stimme (WALL-E-Style)</div>
                  <div class="sw-desc">Freundliche Roboter-Chirps bei Boot-Zwinkern, Ausschalten, Aufwachen aus Schlummermodus, Laden &amp; allen 8 Emotionen</div>
                </div>
                <div class="switch"></div>
              </div>
              <div id="sw-soundTch" class="sw-row" onclick="toggleSysBool('soundTch')">
                <div>
                  <div class="sw-lbl">Touch-Klicks am Display</div>
                  <div class="sw-desc">Dezenter, kurzer Klickton (10 ms) beim Antippen von Buttons am CoreS3-Touchscreen</div>
                </div>
                <div class="switch"></div>
              </div>
            </div>
          </div>

          <div class="card">
            <div class="card-h">Sound-Vorschau <span class="subh">spielt direkt auf dem CoreS3</span></div>
            <p style="margin:0 0 12px;font-size:.82rem;color:var(--mu)">
              Teste die gew&auml;hlte Lautst&auml;rke und h&ouml;re dir die wichtigsten Signale direkt auf dem eingebauten Lautsprecher an. Im 3-Min-Schlummermodus schaltet sich der Lautsprecher automatisch stumm.
            </p>
            <div class="emo-bar" style="gap:9px">
              <button class="btn cy" onclick="playAudioTest(1)">&#129302; Boot-Hallo</button>
              <button class="btn gn" onclick="playAudioTest(2)">&#128752; GPS Ziel-Sats</button>
              <button class="btn pu" onclick="playAudioTest(3)">&#128225; ELRS Gebunden</button>
              <button class="btn gn" onclick="playAudioTest(4)">&#128190; Blackbox Fertig</button>
              <button class="btn cy" onclick="playAudioTest(5)">&#128522; Fr&ouml;hlich-Chirp</button>
              <button class="btn am" onclick="playAudioTest(6)">&#9888;&#65039; Schutz-Warnung</button>
            </div>
          </div>
        </div>
      </section>

      <!-- ============== TAB 6: WLAN & OTA UPDATE ============== -->
      <section id="view-wifi" class="view">
        <div class="subtabs">
          <button class="subtab" onclick="goTab('settings')">Display &amp; System</button>
          <button class="subtab" onclick="goTab('audio')">Audio</button>
          <button class="subtab active" onclick="goTab('wifi')">WLAN &amp; OTA</button>
        </div>

        <div class="page-head">
          <div>
            <h1>WLAN &amp; Firmware-Update (OTA)</h1>
            <p>FieldBuddy mit vorhandenem WLAN verbinden, Hotspot steuern &amp; kabellos aktualisieren</p>
          </div>
        </div>

        <div class="grid-2">
          <div class="card">
            <div class="card-h">Wi-Fi Netzwerk</div>
            <div class="form-grid">
              <div class="field">
                <label>WLAN-Name (SSID)</label>
                <input type="text" id="staSsid" placeholder="SSID eingeben oder scannen">
              </div>
              <div class="field">
                <label>Passwort</label>
                <input type="password" id="staPass" placeholder="Leer = gespeichertes PW">
              </div>
            </div>
            <div class="actions">
              <button class="btn cy" onclick="scanWifi()">WLANs scannen</button>
              <button class="btn gn" onclick="setWifiMode(2)">Mit WLAN verbinden</button>
              <button class="btn pu" onclick="setWifiMode(1)">Hotspot Modus</button>
              <button class="btn rd" onclick="setWifiMode(0)">Wi-Fi aus</button>
            </div>
            <div id="wifiScanStatus" style="margin-top:8px;font-size:.8rem;color:var(--mu)"></div>
            <div id="scanResults" data-raw class="net-list"></div>

            <div style="margin-top:14px;padding-top:12px;border-top:1px solid var(--bd)">
              <div class="card-h" style="margin-bottom:8px">Eigener Hotspot (Name &amp; Passwort)</div>
              <div class="form-grid">
                <div class="field">
                  <label>Hotspot-Name (SSID)</label>
                  <input type="text" id="apSsid" maxlength="32" placeholder="FieldBuddy">
                </div>
                <div class="field">
                  <label>Hotspot-Passwort (mind. 8 Zeichen)</label>
                  <input type="password" id="apPass" maxlength="63" placeholder="Leer = unver&auml;ndert">
                </div>
              </div>
              <div class="actions">
                <button class="btn pu" onclick="saveHotspot()">Hotspot speichern</button>
              </div>
            </div>
          </div>

          <div class="card">
            <div class="card-h">Kabelloses Update (Web-OTA)</div>
            <p style="margin:0 0 8px;font-size:.84rem;color:var(--mu)">
              Wähle <code>fieldbuddy-cores3-ota.bin</code> aus (nicht die merged.bin!).
            </p>
            <label class="dropzone" for="fwFile">
              <input type="file" id="fwFile" accept=".bin" onchange="onFilePick()">
              <strong id="fwFileName">OTA-Datei (.bin) auswählen</strong>
              <span>Tippen oder klicken zum Durchsuchen</span>
            </label>
            <div class="pbar-wrap" id="otaBarWrap" style="display:none">
              <div class="pbar-lbl"><span id="otaMsg">Bereit</span><span id="otaPct">0%</span></div>
              <div class="pbar-bg"><div id="otaBar" class="pbar-fill pu"></div></div>
            </div>
            <div class="actions">
              <button class="btn cy" id="btnUpload" onclick="uploadOta()">Firmware jetzt flashen</button>
            </div>
          </div>
        </div>
      </section>

    </main>
  </div>

  <!-- DESKTOP FOOTER STATUS BAR -->
  <footer class="statusbar">
    <div class="sb-group">
      <span class="sb-item">FC: <b id="sbFc">Getrennt</b></span>
      <span class="sb-item">BLE: <b id="sbBle">Bereit</b></span>
      <span class="sb-item">RX/TX: <b id="sbTraffic">0 B / 0 B</b></span>
    </div>
    <div class="sb-group">
      <span class="sb-item">Wi-Fi: <b id="sbWifi">-</b></span>
      <span class="sb-item">FieldBuddy: <b id="sbBat">--%</b></span>
      <span class="sb-item">FW: <b id="sbFw">-</b></span>
    </div>
  </footer>

  <!-- MOBILE BOTTOM NAVIGATION BAR -->
  <nav class="bnav" aria-label="Mobile Navigation">
    <button class="bnav-btn active" data-mtab="bridge" onclick="goTab('bridge')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="3" width="7" height="7" rx="1"/><rect x="14" y="3" width="7" height="7" rx="1"/><rect x="3" y="14" width="7" height="7" rx="1"/><rect x="14" y="14" width="7" height="7" rx="1"/></svg>
      <span>Bridge</span>
    </button>
    <button class="bnav-btn" data-mtab="gps" onclick="goTab('gps')">
      <span id="mdotGps" class="bnav-dot"></span>
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="9"/><circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3"/></svg>
      <span>GPS</span>
    </button>
    <button class="bnav-btn" data-mtab="weather" onclick="goTab('weather')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M17.5 19H9a7 7 0 1 1 6.71-9h1.79a4.5 4.5 0 1 1 0 9Z"/></svg>
      <span>Wetter</span>
    </button>
    <button class="bnav-btn" data-mtab="blackbox" onclick="goTab('blackbox')">
      <span id="mdotBbl" class="bnav-dot"></span>
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M4 19h16M4 15l4-5 4 3 4-6 4 4"/></svg>
      <span>Blackbox</span>
    </button>
    <button class="bnav-btn" data-mtab="sd" onclick="goTab('sd')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M6 2h9l5 5v15a1 1 0 0 1-1 1H6a1 1 0 0 1-1-1V3a1 1 0 0 1 1-1z"/><path d="M9 6v4M12 6v4M15 6v4"/></svg>
      <span>SD</span>
    </button>
    <button class="bnav-btn" data-mtab="setup" onclick="goTab('settings')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09a1.65 1.65 0 0 0-1-1.51 1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09a1.65 1.65 0 0 0 1.51-1 1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9c.26.6.85 1 1.51 1H21a2 2 0 1 1 0 4h-.09c-.66 0-1.25.4-1.51 1z"/></svg>
      <span>Setup</span>
    </button>
  </nav>

</div>

<!-- FULLSCREEN FIELDBUDDY EYES OVERLAY -->
<div id="eyesModal" class="eyes-modal" onclick="closeEyesModal()">
  <canvas id="eyesFull" width="320" height="240" onclick="event.stopPropagation()"></canvas>
  <div class="modal-dur" onclick="event.stopPropagation()">
    <span class="modal-dur-lbl">Dauer:</span>
    <button class="dur-btn active" data-dur="6" onclick="setEmoteDur(6)">6 s</button>
    <button class="dur-btn" data-dur="15" onclick="setEmoteDur(15)">15 s</button>
    <button class="dur-btn" data-dur="30" onclick="setEmoteDur(30)">30 s</button>
    <button class="dur-btn" data-dur="0" onclick="setEmoteDur(0)">&infin; Dauerhaft</button>
  </div>
  <div class="modal-emos" onclick="event.stopPropagation()">
    <button class="emo-btn" data-emo="1" onclick="triggerEmote(1)">&#128522; Fr&ouml;hlich</button>
    <button class="emo-btn" data-emo="2" onclick="triggerEmote(2)">&#128521; Zwinkern</button>
    <button class="emo-btn love" data-emo="3" onclick="triggerEmote(3)">&#128525; Verliebt</button>
    <button class="emo-btn angry" data-emo="4" onclick="triggerEmote(4)">&#128544; W&uuml;tend</button>
    <button class="emo-btn" data-emo="5" onclick="triggerEmote(5)">&#128558; &Uuml;berrascht</button>
    <button class="emo-btn angry" data-emo="6" onclick="triggerEmote(6)">&#128552; &Auml;ngstlich</button>
    <button class="emo-btn" data-emo="7" onclick="triggerEmote(7)">&#128564; M&uuml;de</button>
    <button class="emo-btn" data-emo="8" onclick="triggerEmote(8)">&#129300; Nachdenklich</button>
    <button class="emo-btn" data-emo="0" onclick="triggerEmote(0)">&#8634; Auto</button>
  </div>
  <div id="eyesModalHint" class="eyes-modal-hint">FieldBuddy &middot; Hintergrund tippen zum Schlie&szlig;en</div>
</div>

<div id="toast" class="toast"></div>

<script>
let st = null;
let ssidInit = false;
let toastTimer = null;
let prevRxBindState = 0;

function $(id){ return document.getElementById(id); }

function showToast(msg, type){
  const t = $('toast');
  t.textContent = msg;
  t.className = 'toast show' + (type ? ' ' + type : '');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => { t.className = 'toast'; }, 3200);
}

let activeTab = 'bridge';

function goTab(tab){
  activeTab = tab;
  document.querySelectorAll('.view').forEach(v => v.classList.remove('active'));
  const target = $('view-' + tab);
  if(target) target.classList.add('active');

  document.querySelectorAll('.nav-item').forEach(b => {
    b.classList.toggle('active', b.dataset.tab === tab);
  });
  const mKey = (tab === 'settings' || tab === 'audio' || tab === 'wifi') ? 'setup' : (tab === 'diag' ? 'bridge' : tab);
  document.querySelectorAll('.bnav-btn').forEach(b => {
    b.classList.toggle('active', b.dataset.mtab === mKey);
  });

  if(tab === 'sd' || tab === 'blackbox') loadSdFiles();
  if(tab === 'sd') loadRecentLogs();
  if(tab === 'gps') refreshGpsSats();
  if(tab === 'weather') refreshWeather();
  if(tab === 'diag') startDiagLoop(); else stopDiagLoop();
  window.scrollTo({top:0, behavior:'instant'});
}

function openEyesModal(){ $('eyesModal').classList.add('open'); }
function closeEyesModal(){ $('eyesModal').classList.remove('open'); }
document.addEventListener('keydown', e => { if(e.key === 'Escape') closeEyesModal(); });

function fmtBytes(b){
  if(b < 1024) return b + ' B';
  if(b < 1048576) return (b / 1024).toFixed(1) + ' KB';
  if(b < 1073741824) return (b / 1048576).toFixed(2) + ' MB';
  return (b / 1073741824).toFixed(2) + ' GB';
}
function fmtTime(sec){
  return String(Math.floor(sec / 60)).padStart(2,'0') + ':' + String(sec % 60).padStart(2,'0');
}
function setSelectSafe(id, val){
  const el = $(id);
  if(el && document.activeElement !== el) el.value = String(val);
}
function esc(s){
  return String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/"/g,'&quot;');
}

/* ================= LANGUAGE: GERMAN SOURCE TEXTS -> ENGLISH ================= */
// The page is written in German. If the device language is not German, every text node that
// appears on the page (also later, and also server messages) is looked up here.
// New German text needs an entry below; data-raw marks content that is never translated.
const EN = {
  // Header, navigation, footer
  'Kein FC':'No FC', '5V OTG umschalten':'Toggle 5V OTG', '5V OTG: AN':'5V OTG: ON', '5V OTG: AUS':'5V OTG: OFF',
  'Klicken für Vollbild-Augen':'Click for fullscreen eyes', 'Tippen für Vollbild-Augen':'Tap for fullscreen eyes',
  'FieldBuddy bereit':'FieldBuddy ready', 'Bridge & Übersicht':'Bridge & Overview', 'Quad-Diagnose':'Quad Diagnostics',
  'AUS':'OFF', 'AN':'ON', 'Flugwetter':'Flight Weather', 'Wetter':'Weather', 'SD-Karte & Logs':'SD Card & Logs', 'Konfiguration':'Configuration',
  'WLAN & OTA Update':'Wi-Fi & OTA Update', 'WLAN & OTA':'Wi-Fi & OTA', 'Getrennt':'Disconnected', 'Bereit':'Ready',
  // Bridge
  'Live-Telemetrie, Schnellaktionen & Bluetooth-MSP-Bridge':'Live telemetry, quick actions & Bluetooth MSP bridge',
  'BLE Bereit':'BLE ready', 'BLE Aktiv':'BLE active', 'FC Temperatur':'FC Temperature', 'Core-Sensor':'Core sensor', 'Keine Zelle':'No cell',
  'Kein LiPo':'No LiPo', 'GPS Satelliten':'GPS Satellites', 'Warm-Up pausiert':'Warm-up paused', 'Aktiv':'Active',
  'Schnellaktionen':'Quick Actions', 'identisch zum CoreS3-Touchscreen':'same as on the CoreS3 touchscreen',
  'ELRS Bind starten':'Start ELRS bind', 'ELRS gebunden!':'ELRS bound!', 'Warte auf Funke...':'Waiting for radio...', 'Öffnen':'Open',
  'AN (5V aktiv)':'ON (5V active)', 'FieldBuddy System & Funk':'FieldBuddy System & Radio', 'Wi-Fi Modus':'Wi-Fi mode', 'FieldBuddy Akku':'FieldBuddy battery',
  '5V OTG Ausgang':'5V OTG output', 'VERBUNDEN':'CONNECTED', 'Warte auf USB-FC':'Waiting for USB FC', 'Keine SD':'No SD card',
  'ELRS erfolgreich gebunden! Funksignal aktiv':'ELRS bound! Radio link is up', 'ELRS Bind abgelaufen – kein RX-Signal erkannt':'ELRS bind timed out – no RX signal found',
  'Sende ELRS Bind Befehl...':'Sending ELRS bind command...', 'Bind-Befehl fehlgeschlagen':'Bind command failed', 'Nicht verfuegbar':'Not available',
  '5V OTG ausgeschaltet':'5V OTG switched off', '5V OTG eingeschaltet':'5V OTG switched on',
  'Externes 5V aktiv - OTG 5V bleibt sicherheitshalber AUS':'External 5V present - 5V OTG stays OFF for safety',
  // Quad diagnostics
  'Quad-Diagnose & Pre-Flight Check':'Quad Diagnostics & Pre-Flight Check',
  '100 % sicher mit montierten Props – Arming-Blocker, RC-Schalter, Crash-Check, Acc-Kalibrierung, Profile & UARTs':'100% props-on safe – arming blockers, RC switches, crash check, Acc calibration, profiles & UARTs',
  '1. Pre-Flight Ampel & Arming-Blocker':'1. Pre-Flight Status & Arming Blockers', 'Warte auf FC...':'Waiting for FC...', 'Arming-Status':'Arming status', 'Lese Status...':'Reading status...',
  'Sensoren':'Sensors', 'Akku / Ruhestrom':'Battery / Idle Current', 'VTX Status':'VTX Status', 'Speicherbelegung':'Memory usage',
  '2. Live Empfänger & Modi':'2. Live Receiver & Modes', 'Aktive Betaflight-Modi (Schalter testen)':'Active Betaflight modes (test your switches)', 'Keine aktiven Modi':'No active modes',
  'Keine aktiven Modi (Schalter umlegen zum Testen)':'No active modes (flip a switch to test)', 'Warte auf RC-Kanäle (':'Waiting for RC channels (',
  '3 & 4. Crash-Check (Lage / Gyro) & Acc-Kalibrierung':'3 & 4. Crash Check (Attitude / Gyro) & Acc Calibration', 'Yaw (Kurs)':'Yaw (heading)', 'Gyro-Ruhe (Spread)':'Gyro noise (spread)',
  'Quad eben & still hinstellen':'Place the quad level & still', 'Acc kalibrieren':'Calibrate Acc', '5. Aktives PID- & Rate-Profil':'5. Active PID & Rate Profile',
  '1-Tipp Wechsel (speichert ohne Reboot)':'1-tap switch (saved without reboot)', 'PID-Profil':'PID profile', 'Rate-Profil':'Rate profile',
  '6. UART- & Setup-Übersicht':'6. UART & Setup Overview', 'Warte auf FC-Setup...':'Waiting for FC setup...', 'Belegte Funktionen':'Assigned functions', 'Warte auf UART-Konfiguration...':'Waiting for UART configuration...',
  'Lade UART-Belegung...':'Loading UART assignment...', 'Ungenutzt':'Unused', 'Warte auf IMU...':'Waiting for IMU...', 'Kein FC verbunden':'No FC connected',
  'Kein Flight Controller per USB-C verbunden':'No flight controller connected via USB-C', 'Kein Flight Controller per USB-C verbunden.':'No flight controller connected via USB-C.',
  'Quad per USB-C anstecken (ohne LiPo ggf. 5V OTG einschalten)':'Plug in your quad via USB-C (without a LiPo, turn on 5V OTG if needed)',
  'BLE aktiv':'BLE active', 'Blackbox aktiv':'Blackbox active', 'PAUSE':'PAUSED', 'FC verbunden – Diagnose pausiert':'FC connected – diagnostics paused', 'Diagnose pausiert':'Diagnostics paused', 'FC verbunden':'FC connected',
  'Betaflight-App ist per Bluetooth verbunden. Dort trennen, dann startet die Diagnose automatisch.':'The Betaflight app is connected via Bluetooth. Disconnect there and diagnostics start automatically.',
  'Blackbox-Vorgang läuft. Die Diagnose startet danach automatisch.':'A Blackbox task is running. Diagnostics start automatically afterwards.',
  'Lese FC...':'Reading FC...', 'ARMING BLOCKIERT':'ARMING BLOCKED', 'ACHTUNG PRÜFEN':'PLEASE CHECK', 'HINWEISE':'NOTES', 'Lese Arming-Flags...':'Reading arming flags...',
  '✓ Keine Arming-Blocker aktiv':'✓ No arming blockers', 'Keine':'None', 'Nur USB':'USB only', 'Kein Flugakku angesteckt':'No flight pack connected',
  'ACHTUNG: VTX im PIT-MODE!':'WARNING: VTX in PIT MODE!', 'VTX aktiv':'VTX active', 'Kein SmartAudio/Tramp':'No SmartAudio/Tramp', 'Kein Dataflash':'No dataflash',
  'Keine RC-Daten – Funke einschalten & Empfänger prüfen.':'No RC data – turn on your radio & check the receiver.',
  'Gyro ruhig (OK)':'Gyro calm (OK)', 'Bewegung / leicht':'Slight movement', 'Stark bewegt / Rauschen':'Strong movement / noise',
  'Kein Gyro erkannt':'No gyro detected', 'Failsafe aktiv':'Failsafe active', 'Kein RC-Empfang':'No RC signal', 'RX-Recovery':'RX recovery', 'Failsafe-Schalter':'Failsafe switch', 'Runaway Takeoff':'Runaway takeoff',
  'Crash erkannt':'Crash detected', 'Gas nicht auf 0':'Throttle not at 0', 'Quad steht zu schräg':'Quad is tilted too far', 'FC bootet noch':'FC still booting', 'Pre-Arm fehlt':'Pre-arm missing',
  'CPU-Last zu hoch':'CPU load too high', 'Kalibrierung läuft':'Calibrating', 'CLI aktiv':'CLI active', 'OSD-Menü offen':'OSD menu open', 'BST aktiv':'BST active', 'USB/MSP aktiv (normal)':'USB/MSP active (normal)',
  'Paralyze aktiv':'Paralyze active', 'Warte auf GPS-Fix':'Waiting for GPS fix', 'GPS-Rescue aktiv':'GPS rescue active', 'RPM-Filter / DShot':'RPM filter / DShot', 'FC-Neustart nötig':'FC reboot required',
  'DShot Bitbang':'DShot bitbang', 'Acc nicht kalibriert':'Acc not calibrated', 'Kein Motor-Protokoll':'No motor protocol', 'Arm-Schalter schon AN':'Arm switch already ON',
  'FC hat die Kalibrierung bestätigt – Quad 2 Sek. ruhig halten!':'FC confirmed the calibration – keep the quad still for 2 s!', 'Keine Bestätigung vom FC – bitte erneut versuchen':'No confirmation from the FC – please try again',
  'Acc-Kalibrierung gesendet – Quad ruhig halten!':'Acc calibration sent – keep the quad still!', 'Erst Betaflight-App / Blackbox trennen':'Disconnect the Betaflight app / wait for Blackbox first',
  'Ungültiges PID-Profil':'Invalid PID profile', 'Ungültiges Rate-Profil':'Invalid rate profile', 'Parameter pid oder rate fehlt':'Parameter pid or rate is missing',
  // GPS
  'GPS Warm-Up & Satelliten':'GPS Warm-Up & Satellites', 'Satelliten vor dem Flug vorwärmen & Signalstärken (C/N0) wie in Betaflight prüfen':'Lock satellites before the flight & check signal strength (C/N0) like in Betaflight',
  'Pausiert':'Paused', 'Satelliten & Empfang':'Satellites & Reception', 'MAX GESEHEN':'MAX SEEN',
  'Warm-Up starten':'Start warm-up', 'Warm-Up beenden':'Stop warm-up', 'GPS Telemetrie & Position':'GPS Telemetry & Position', 'Fix Status':'Fix status', 'HDOP Genauigkeit':'HDOP accuracy',
  'Höhe (ab 3D Fix)':'Altitude (from 3D fix)', 'Speed / Kurs':'Speed / course', 'Pakete / Fehler / TO':'Packets / errors / TO', 'Warm-Up Laufzeit':'Warm-up time',
  'Satelliten-Signalstärke (GNSS / C/N0)':'Satellite Signal Strength (GNSS / C/N0)', 'Signalstärke (dBHz)':'Signal strength (dBHz)',
  'Öffne diesen Tab bei verbundenem FC, um die Satelliten-Liste live zu laden.':'Open this tab with an FC connected to load the live satellite list.',
  'Warte auf Einzel-Satelliten-Daten (':'Waiting for per-satellite data (', 'Tipp: Im Freien oder am Fenster testen – ohne LiPo ggf.':'Tip: test outdoors or at a window – without a LiPo, turn on', 'einschalten.':'if needed.',
  '3D FIX BEREIT!':'3D FIX READY!', 'Sats gefunden!':'Sats found!', 'Suche Sats...':'Searching sats...', 'Im Fix':'In fix', 'Erfasst':'Acquired', 'Suche':'Searching', 'Kein Sig.':'No signal',
  // Weather
  'Flugwetter (Open-Meteo)':'Flight Weather (Open-Meteo)', 'Wind, Böen & Regen für deine FPV-Session – automatischer Abruf alle 20 Min. im WLAN mit Internet':'Wind, gusts & rain for your FPV session – updated every 20 min on Wi-Fi with internet',
  'Aktuelles Flugwetter':'Current Flight Weather', 'Noch keine Daten':'No data yet', 'Kein Standort gesetzt':'No location set', 'Lege unten deinen Flugspot fest':'Set your flying spot below',
  'Jetzt aktualisieren':'Refresh now', 'Lade Wetter...':'Loading weather...', 'Windböen':'Gusts', 'Spitzenböen':'Peak gusts', 'Regen':'Rain', 'Luftfeuchte':'Humidity', '4-Stunden Vorschau':'4-Hour Forecast', 'Warte auf Wetterdaten...':'Waiting for weather data...',
  'Standort an FieldBuddy senden':'Send Location to FieldBuddy', 'wird dauerhaft im Gerät gespeichert':'stored permanently on the device', 'Ort oder PLZ suchen (im WLAN mit Internet)':'Search city or ZIP code (Wi-Fi with internet)',
  'z. B. Berlin, München, 10115':'e.g. London, Denver, 80202', 'Ort suchen':'Search', 'Ortsname (Anzeige)':'Place name (display)', 'z. B. Flugwiese Nord':'e.g. North Field', 'Breitengrad (Latitude)':'Latitude', 'Längengrad (Longitude)':'Longitude',
  'z. B. 52.5200':'e.g. 52.5200', 'z. B. 13.4050':'e.g. 13.4050', 'Standort speichern':'Save location', 'Vom Quad-GPS übernehmen':'Copy from quad GPS', 'Browser-Standort nutzen':'Use browser location',
  'Klar':'Clear', 'Überwiegend klar':'Mostly clear', 'Teilweise bewölkt':'Partly cloudy', 'Bedeckt':'Overcast', 'Nebel':'Fog', 'Nieselregen':'Drizzle', 'Schnee':'Snow', 'Gewitter':'Thunderstorm',
  'WLAN-Internet aktiv':'Wi-Fi internet active', 'Offline (Cache)':'Offline (cached)', 'Kein Ort':'No location', 'Suche unten deinen Ort oder übernimm das Quad-GPS':'Search your place below or copy the quad GPS', 'Lädt...':'Loading...', 'Warte...':'Waiting...',
  'Klicke auf Aktualisieren':'Click refresh', 'WLAN-Station mit Internet nötig':'Needs Wi-Fi with internet', 'FLUG OK':'FLY OK', 'WINDIG / ACHTUNG':'WINDY / CAUTION', 'FLUGWARNUNG':'FLIGHT WARNING', 'Gerade aktualisiert':'Just updated',
  'Bitte mindestens 2 Zeichen eingeben':'Please enter at least 2 characters', 'Suche Ort über Open-Meteo...':'Searching via Open-Meteo...', 'Kein passender Ort gefunden.':'No matching place found.', 'Suche fehlgeschlagen.':'Search failed.',
  'Ortssuche braucht WLAN-Internet (im Hotspot-Modus bitte Koordinaten manuell eingeben oder Quad-GPS nutzen).':'Place search needs Wi-Fi internet (in hotspot mode, enter coordinates manually or use the quad GPS).',
  'Bitte Breiten- und Längengrad angeben':'Please enter latitude and longitude', 'Browser unterstützt keine Standortabfrage':'This browser has no location support', 'Frage Browser-Standort ab...':'Asking the browser for your location...', 'Mein Standort':'My location',
  'Browser blockiert GPS über HTTP – bitte Ort suchen, manuell eingeben oder Quad-GPS nutzen':'The browser blocks location over HTTP – search a place, enter it manually or use the quad GPS',
  'Breitengrad und Längengrad erforderlich':'Latitude and longitude required', 'Ungültige Koordinaten':'Invalid coordinates', 'Standort gespeichert!':'Location saved!', 'WLAN mit Internet erforderlich':'Wi-Fi with internet required',
  'Bitte zuerst einen Standort festlegen':'Please set a location first', 'Wetter wird aktualisiert...':'Updating weather...', 'Kein Quad-GPS verfügbar':'No quad GPS available', 'Kein aktiver 3D-GPS-Fix vom Quad':'No active 3D GPS fix from the quad',
  'Parse-Fehler':'Invalid response', 'Verbindung fehlgeschlagen':'Connection failed',
  // Blackbox and SD
  'FC Dataflash direkt auf die MicroSD sichern (Dateiname mit Nummer, Datum und Quad-Name, überschreibt nie)':'Save the FC dataflash straight to MicroSD (file name with number, date and quad name, never overwrites)',
  'FC Dataflash Speicher':'FC Dataflash Memory', 'Auf SD herunterladen':'Save to SD', 'Abbrechen':'Cancel', 'Sichern & leeren':'Save & erase', 'FC Dataflash leeren':'Erase FC dataflash', 'Gespeicherte Blackbox-Dateien (.BBL)':'Saved Blackbox Files (.BBL)',
  'Aktualisieren':'Refresh', 'Lade Dateien...':'Loading files...', 'Log auf SD sichern und danach den FC-Speicher leeren? Geleert wird nur, wenn die Datei vollständig gespeichert ist.':'Save the log to SD and then erase the FC memory? It is only erased once the file is completely saved.',
  'Sichern gestartet, danach wird geleert':'Saving, will erase afterwards', 'Blackbox Download gestartet':'Blackbox download started', 'Vorgang abgebrochen':'Canceled', 'Abgebrochen':'Canceled', 'FC Blackbox Dataflash wirklich komplett leeren?':'Really erase the entire FC Blackbox dataflash?',
  'ACHTUNG: Dieses Log ist NICHT vollständig auf SD gesichert und geht verloren! Trotzdem leeren?':'WARNING: This log is NOT completely saved to SD and will be lost! Erase anyway?', 'FC Dataflash wird geleert...':'Erasing FC dataflash...', 'Nicht bereit':'Not ready',
  'Blackbox-Log ist noch nicht vollständig auf SD gesichert':'The Blackbox log is not completely saved to SD yet', 'Keine SD-Karte gemountet':'No SD card mounted', 'FC Flash ist leer (0 B)':'FC flash is empty (0 B)', 'Zu wenig Platz auf SD':'Not enough space on SD', 'Kein Dateiname frei':'No free file name',
  'Datei existiert bereits!':'File already exists!', 'SD-Datei oeffnen fehlgeschl.':'Could not open SD file', 'Loesche FC Dataflash...':'Erasing FC dataflash...', 'FC Dataflash geleert!':'FC dataflash erased!', 'SD-Schreibfehler!':'SD write error!', 'FC Verbindung getrennt!':'FC disconnected!',
  'MSP Timeout beim Lesen':'MSP read timeout', 'Erase Timeout (>45s)':'Erase timeout (>45 s)', 'Fehler':'Error',
  'MicroSD-Karte & Debug-Logs':'MicroSD Card & Debug Logs', 'Speicherverwaltung, FAT32-Formatierung und Datei-Download':'Storage, FAT32 formatting and file download', 'SD-Status & Aktionen':'SD Status & Actions', 'Lade SD-Status...':'Loading SD status...', 'SD neu erkennen':'Detect SD again',
  'Liste aktualisieren':'Refresh list', 'Debug-Log leeren':'Clear debug log', 'Als FAT32 formatieren':'Format as FAT32', 'Live Debug-Log (RAM & Diagnose)':'Live Debug Log (RAM & Diagnostics)', 'Kopieren':'Copy',
  'Zeigt die letzten ~6 KB Diagnose-Logs direkt aus dem RAM (BLE-Trenngründe, MSP-Spur, USB-Fehler, VBUS/Heap, Loop-Stalls) – funktioniert auch ohne SD-Karte.':'Shows the last ~6 KB of diagnostic logs straight from RAM (BLE disconnect reasons, MSP trace, USB errors, VBUS/heap, loop stalls) – works without an SD card. Log entries are in German.',
  'Alle Dateien (/blackbox & /logs)':'All Files (/blackbox & /logs)', 'Lade Dateiliste...':'Loading file list...', 'Nicht gemountet':'Not mounted', 'Keine FAT32-SD-Karte erkannt.':'No FAT32 SD card found.', 'Keine SD-Karte eingelegt.':'No SD card inserted.', 'Keine SD-Karte':'No SD card',
  'Noch keine Blackbox-Logs (.BBL) auf der SD.':'No Blackbox logs (.BBL) on the SD card yet.', 'Noch keine Dateien vorhanden.':'No files yet.', 'Fehler beim Laden der SD-Dateiliste.':'Could not load the SD file list.',
  'ACHTUNG: MicroSD wirklich als FAT32 formatieren? ALLE Daten werden gelöscht!':'WARNING: Really format the MicroSD as FAT32? ALL data will be erased!', 'Letzte Bestätigung: Jetzt formatieren?':'Last confirmation: format now?', 'Formatiere MicroSD als FAT32...':'Formatting MicroSD as FAT32...',
  'Debug-Log (RAM & /logs/bridge.log) wirklich leeren?':'Really clear the debug log (RAM & /logs/bridge.log)?', 'Debug-Log geleert':'Debug log cleared', '(Noch keine Diagnose-Einträge seit Boot)':'(No diagnostic entries since boot)', 'Fehler beim Laden der RAM-Logs.':'Could not load the RAM logs.',
  'Diagnose-Log kopiert!':'Diagnostic log copied!', 'Text markiert – jetzt kopieren':'Text selected – copy it now', 'Lade Diagnose-Log...':'Loading diagnostic log...', 'SD nicht gemountet':'SD not mounted', 'Ungueltiger Dateipfad':'Invalid file path', 'Datei nicht gefunden':'File not found',
  'SD bereit':'SD ready', 'SD Manager fehlt':'SD manager missing', 'Blackbox Vorgang laeuft':'Blackbox task running', 'SD erfolgreich als FAT32 formatiert!':'SD formatted as FAT32!', 'Format fehlgeschlagen':'Format failed', 'Bereit (FAT32)':'Ready (FAT32)', 'SPI Treiber Fehler':'SPI driver error',
  'Keine SD am SPI (Pin 4)':'No SD on SPI (pin 4)', 'SD Init fehlgeschlagen':'SD init failed', 'Kein RAM fuer Format':'Not enough RAM to format', 'Mount nach Format fail':'Mount after format failed', 'keine SD':'no SD card',
  // Display & system
  'Synchronisiert in Echtzeit mit dem FieldBuddy-Touchscreen (gespeichert im NVS)':'Synced live with the FieldBuddy touchscreen (stored in NVS)', 'Geräte-Auslastung (CoreS3 / ESP32-S3)':'Device Load (CoreS3 / ESP32-S3)', 'CPU / Loop-Last':'CPU / loop load', 'Interner RAM (Heap)':'Internal RAM (heap)', 'PSRAM (Extern)':'PSRAM (external)', 'Flash (App-Slot)':'Flash (app slot)',
  'Takt -- MHz':'Clock -- MHz', '-- / -- KB belegt':'-- / -- KB used', 'Min frei: -- KB':'Min free: -- KB', '-- / -- MB belegt':'-- / -- MB used', 'CoreS3 Akku (VBAT)':'CoreS3 battery (VBAT)', 'WLAN-Signal':'Wi-Fi signal', 'Kein PSRAM aktiv':'No PSRAM active', '5V OTG aktiv':'5V OTG active', 'Kein USB-In':'No USB in',
  'Telemetrie-Leiste am FieldBuddy':'Telemetry Bar on FieldBuddy', 'FC Temperatur (°C)':'FC temperature (°C)', 'Farbcodierte Core-Temperatur':'Color-coded core temperature', 'LiPo Spannung (VBAT)':'LiPo voltage (VBAT)', 'Gesamtspannung & Zellwarnung':'Total voltage & cell warning', 'FC CPU-Last (%)':'FC CPU load (%)', 'Prozessorauslastung des FC':'Processor load of the FC',
  'SmartAudio / MSP VTX Info':'SmartAudio / MSP VTX info', 'RX / TX Traffic':'RX / TX traffic', 'Live-Datenzähler (Reset bei Trennung)':'Live data counter (resets on disconnect)', 'Geräte-Einstellungen':'Device Settings', 'Sprache / Language':'Language', 'Schlummermodus (Sparmodus)':'Snooze mode (power saving)', 'AUS / OFF':'OFF', 'AN / ON':'ON',
  '3 Minuten':'3 minutes', '5 Minuten':'5 minutes', '10 Minuten':'10 minutes', 'Display-Helligkeit':'Display brightness', 'Niedrig':'Low', 'Mittel':'Medium', 'Hell':'Bright', 'Display-Rotation':'Display rotation', '180° (Kopfüber)':'180° (upside down)', 'GPS Ziel-Satelliten':'GPS target satellites', 'SD Debug-Logging':'SD debug logging',
  '8 Satelliten':'8 satellites', '10 Satelliten':'10 satellites', '12 Satelliten':'12 satellites', '16 Satelliten':'16 satellites', '5V OTG Auto-Aus beim Abstecken':'5V OTG auto-off on unplug', 'Schaltet 5V OTG automatisch ab, sobald der FC getrennt wird':'Turns 5V OTG off as soon as the FC is disconnected',
  'Wi-Fi während BLE-Session pausieren':'Pause Wi-Fi during BLE session', 'Verhindert 2,4-GHz-Funkkollisionen in Betaflight – schaltet Wi-Fi nach dem Trennen sofort wieder ein':'Avoids 2.4 GHz interference in Betaflight – Wi-Fi comes back right after disconnecting', 'Oder seitlichen Power-Knopf ~1 s halten':'Or hold the side power button for ~1 s', 'FieldBuddy ausschalten':'Power off FieldBuddy',
  'FieldBuddy jetzt sauber ausschalten?':'Power off FieldBuddy now?', 'FieldBuddy fährt herunter...':'FieldBuddy is shutting down...', 'Ausschalten während aktivem Transfer nicht möglich':'Cannot power off during a transfer', 'Einstellungen gespeichert':'Settings saved',
  'Augen & Verhalten':'Eyes & Behavior', 'Design, Farbe, Symbole & Animationen (klicke links auf die Augen für Emotionen)':'Design, color, icons & animations (click the eyes for emotions)', 'Augen-Design':'Eye design', 'Glatt (Klassisch)':'Smooth (classic)', 'LED-Matrix (Eckig)':'LED matrix (square)', 'Analog-FPV (CRT-Scanlines)':'Analog FPV (CRT scanlines)',
  'Neon-Outline (Cyber-Holo)':'Neon outline (cyber holo)', 'FPV-Optik (Kamera-HUD)':'FPV optics (camera HUD)', 'Lebendige Pupillen (WALL-E)':'Expressive pupils (WALL-E)', 'Dot-Matrix (Runde Punkte)':'Dot matrix (round dots)', 'Standard-Augenfarbe':'Default eye color', 'Eisblau (Standard)':'Ice blue (default)', 'Neon-Grün':'Neon green', 'Cyber-Lila':'Cyber purple',
  'Amber-Orange':'Amber orange', 'Hot-Pink':'Hot pink', 'Reinweiß':'Pure white', 'Augen Idle-Timer':'Eyes idle timer', '10 Sekunden':'10 seconds', '30 Sekunden':'30 seconds', '60 Sekunden':'60 seconds', '6 Sekunden':'6 seconds', '15 Sekunden':'15 seconds', 'Animations-Tempo':'Animation speed', 'Ruhig (Schreibtisch)':'Calm (desk)', 'Lebhaft':'Lively',
  'Emotions-Dauer (Vollbild-Buttons)':'Emotion duration (fullscreen buttons)', 'Dauerhaft (bis Auto / Touch)':'Permanent (until Auto / touch)', 'Akku-% im Idle-Gesicht':'Battery % on the idle face', 'Nur bei ≤ 5 %':'Only at ≤ 5%', 'Immer anzeigen':'Always show', 'Ausblenden':'Hide', 'WLAN-Symbol im Gesicht':'Wi-Fi icon on the face',
  'Zeigt die farbcodierten Funkwellen über den Augen bei aktivem WLAN':'Shows color-coded Wi-Fi waves above the eyes while Wi-Fi is on', 'Wetter-Effekte im Gesicht':'Weather effects on the face', 'Sonnenbrille bei Sonne, Regentropfen, Gewitter, Schnee oder Windstreifen im Idle':'Sunglasses, raindrops, thunderstorm, snow or wind streaks when idle', 'Akku- & Lade-Stimmung':'Battery & charging mood',
  'Wechselt Farbe & Ausdruck automatisch beim Laden (Grün) und wenig Akku (Gelb/Rot)':'Changes color & expression while charging (green) and on low battery (yellow/red)', 'Boot- & Ausschalt-Animationen':'Boot & shutdown animations', 'Zwinkern beim Einschalten und müdes Einschlafen beim Ausschalten':'Winks at power-on and falls asleep at power-off',
  // Audio
  '1-W-Lautsprecher des CoreS3 SE (AW88298) – Feld-Signaltöne, Buddy-Stimme & Touch-Klicks':'1 W speaker of the CoreS3 SE (AW88298) – field signals, buddy voice & touch clicks', 'Lautstärke & Kategorien':'Volume & Categories', 'Master-Lautstärke':'Master volume', 'Stumm':'Mute', 'Leise':'Low', 'Laut':'Loud', 'LEISE':'LOW', 'MITTEL':'MEDIUM', 'LAUT':'LOUD', 'Stumm (AUS)':'Muted (OFF)',
  'Feld-Signaltöne':'Field signals', 'GPS 3D-Fix & Ziel-Sats, ELRS Bind, Blackbox fertig, ACC-Kalibrierung, PID/Rate-Pips, FC/BLE, OTG-Schutz & Akku ≤ 5 %':'GPS 3D fix & target sats, ELRS bind, Blackbox done, Acc calibration, PID/rate pips, FC/BLE, OTG protection & battery ≤ 5%', 'Buddy-Stimme (WALL-E-Style)':'Buddy voice (WALL-E style)',
  'Freundliche Roboter-Chirps bei Boot-Zwinkern, Ausschalten, Aufwachen aus Schlummermodus, Laden & allen 8 Emotionen':'Friendly robot chirps for boot wink, power-off, waking up from snooze, charging & all 8 emotions', 'Touch-Klicks am Display':'Touch clicks on the display', 'Dezenter, kurzer Klickton (10 ms) beim Antippen von Buttons am CoreS3-Touchscreen':'Short, subtle click (10 ms) when tapping buttons on the CoreS3 touchscreen',
  'Sound-Vorschau':'Sound Preview', 'spielt direkt auf dem CoreS3':'plays on the CoreS3', 'Teste die gewählte Lautstärke und höre dir die wichtigsten Signale direkt auf dem eingebauten Lautsprecher an. Im 3-Min-Schlummermodus schaltet sich der Lautsprecher automatisch stumm.':'Try the selected volume and listen to the main signals on the built-in speaker. In 3-min snooze mode the speaker mutes itself.',
  '🤖 Boot-Hallo':'🤖 Boot hello', '🛰 GPS Ziel-Sats':'🛰 GPS target sats', '📡 ELRS Gebunden':'📡 ELRS bound', '💾 Blackbox Fertig':'💾 Blackbox done', '😊 Fröhlich-Chirp':'😊 Happy chirp', '⚠️ Schutz-Warnung':'⚠️ Protection alert', 'Lautstärke ist auf Stumm – erst eine Lautstärke wählen':'Volume is muted – choose a volume first',
  // Wi-Fi & OTA
  'WLAN & Firmware-Update (OTA)':'Wi-Fi & Firmware Update (OTA)', 'FieldBuddy mit vorhandenem WLAN verbinden, Hotspot steuern & kabellos aktualisieren':'Join your Wi-Fi, control the hotspot & update wirelessly', 'Wi-Fi Netzwerk':'Wi-Fi Network', 'WLAN-Name (SSID)':'Wi-Fi name (SSID)', 'SSID eingeben oder scannen':'Enter SSID or scan', 'Passwort':'Password', 'Leer = gespeichertes PW':'Empty = saved password',
  'WLANs scannen':'Scan Wi-Fi', 'Mit WLAN verbinden':'Join Wi-Fi', 'Hotspot Modus':'Hotspot mode', 'Wi-Fi aus':'Wi-Fi off', 'Eigener Hotspot (Name & Passwort)':'Custom Hotspot (Name & Password)', 'Hotspot-Name (SSID)':'Hotspot name (SSID)', 'Hotspot-Passwort (mind. 8 Zeichen)':'Hotspot password (min. 8 characters)', 'Leer = unverändert':'Empty = unchanged', 'Hotspot speichern':'Save hotspot',
  'Kabelloses Update (Web-OTA)':'Wireless Update (Web OTA)', 'Wähle':'Choose', 'aus (nicht die merged.bin!).':'(not the merged.bin!).', 'OTA-Datei (.bin) auswählen':'Choose OTA file (.bin)', 'Tippen oder klicken zum Durchsuchen':'Tap or click to browse', 'Firmware jetzt flashen':'Flash firmware now',
  'Hotspot-Passwort braucht mind. 8 Zeichen (WPA2)':'Hotspot password needs at least 8 characters (WPA2)', 'Hotspot-Daten gespeichert!':'Hotspot settings saved!', 'Ungueltiger Modus':'Invalid mode', 'Scanne WLAN-Netzwerke...':'Scanning Wi-Fi networks...', 'Keine WLANs gefunden.':'No Wi-Fi networks found.', 'WLAN-Scan fehlgeschlagen.':'Wi-Fi scan failed.',
  'Bitte zuerst WLAN-SSID eingeben oder scannen':'Please enter or scan a Wi-Fi SSID first', 'Wi-Fi ausschalten? Die Web-Oberfläche wird dadurch getrennt.':'Turn off Wi-Fi? This disconnects the web interface.', 'Hotspot aktiv (FieldBuddy / 192.168.4.1)':'Hotspot active (192.168.4.1)', 'Wi-Fi wird ausgeschaltet...':'Turning off Wi-Fi...',
  'Blackbox-Vorgang läuft – bitte erst abwarten':'Blackbox task running – please wait', 'Blackbox-Vorgang laeuft - bitte erst abwarten':'Blackbox task running - please wait', 'Bitte zuerst eine .bin-Datei auswählen':'Please choose a .bin file first', 'Lade Firmware hoch...':'Uploading firmware...', 'Flashe Firmware...':'Flashing firmware...',
  'Update OK! FieldBuddy startet neu...':'Update OK! FieldBuddy is restarting...', 'Update erfolgreich! Neustart...':'Update successful! Restarting...', 'Verbindung unterbrochen.':'Connection lost.', 'Verbindung unterbrochen':'Connection lost', 'Falscher Dateityp: bitte fieldbuddy-cores3-ota.bin nutzen!':'Wrong file: please use fieldbuddy-cores3-ota.bin!',
  'Ungueltige Datei (bitte fieldbuddy-cores3-ota.bin nutzen)':'Invalid file (please use fieldbuddy-cores3-ota.bin)', 'Upload abgebrochen':'Upload aborted', 'OTA fehlgeschlagen':'OTA failed',
  // Eyes
  'Lädt':'Charging', 'Fröhlich!':'Happy!', 'Akku niedrig (≤20%)':'Battery low (≤20%)', 'Akku schwach (<10%)':'Battery weak (<10%)', 'Kritisch! (≤5%)':'Critical! (≤5%)', 'Zwinkert':'Winking', 'Verliebt ♥':'In love ♥', 'Wütend!':'Angry!', 'Überrascht!':'Surprised!', 'Ängstlich!':'Scared!', 'Müde...':'Sleepy...', 'Nachdenklich...':'Thinking...', 'Nachdenklich':'Thinking', 'Nachdenklich (FC aktiv)':'Thinking (FC active)',
  'Update OK! Neustart...':'Update OK! Restarting...', 'Update Fehler!':'Update error!', 'UPDATE FEHLER':'UPDATE ERROR', 'Dauer:':'Duration:', '∞ Dauerhaft':'∞ Permanent', '😊 Fröhlich':'😊 Happy', '😉 Zwinkern':'😉 Wink', '😍 Verliebt':'😍 In love', '😠 Wütend':'😠 Angry', '😮 Überrascht':'😮 Surprised', '😨 Ängstlich':'😨 Scared', '😴 Müde':'😴 Sleepy', '🤔 Nachdenklich':'🤔 Thinking',
  'Dauerhaft':'Permanent', 'Hintergrund tippen zum Schließen':'tap the background to close', 'Ungültige Emotion':'Invalid emotion'
};
// Texts with values in them. $1 and $2 are inserted as they are, functions translate the rest again.
const EN_RULES = [
  [/^(\d+)S LiPo erkannt$/, '$1S LiPo detected'], [/^(.+) belegt \(OTA-Slot\)$/, '$1 used (OTA slot)'], [/^(.+) belegt$/, '$1 used'],
  [/^(\S+) MB frei$/, '$1 MB free'], [/^(\S+) MB frei \((\d+) BBL\)$/, '$1 MB free ($2 BBL)'], [/^FAT32 bereit: (\S+) MB frei von (\S+) MB$/, 'FAT32 ready: $1 MB free of $2 MB'],
  [/^Min frei: (.+)$/, 'Min free: $1'], [/^Verbunden \(MTU (\d+)\)$/, 'Connected (MTU $1)'], [/^Aktiv \(MTU (\d+)\)$/, 'Active (MTU $1)'], [/^WLAN: (.*)$/, 'Wi-Fi: $1'], [/^(\d+%) \(Lädt\)$/, '$1 (charging)'],
  [/^Sats verloren \(Max (\d+)\)$/, 'Sats lost (max $1)'], [/^(\d+) sichtbar$/, '$1 visible'], [/^(\d+) im Fix$/, '$1 in fix'], [/^(\S+) V\/Z$/, '$1 V/cell'], [/^I2C-Fehler: (\d+)$/, 'I2C errors: $1'], [/^PID-Loop: (.+)$/, 'PID loop: $1'],
  [/^Vor (\d+) Min\. aktualisiert$/, 'Updated $1 min ago'], [/^Richtung: (\S+)(.*)$/, (m, d, r) => 'Direction: ' + d.replace(/O/g, 'E') + r], [/^(\d+) Treffer \(antippen zum Übernehmen\):$/, '$1 results (tap to use):'],
  [/^(\d+) Netzwerke gefunden \(antippen zum Übernehmen\):$/, '$1 networks found (tap to use):'], [/^SSID übernommen: (.*)$/, 'SSID selected: $1'], [/^Verbinde mit "(.*)"\.\.\. Neue IP am Display!$/, 'Joining "$1"... New IP on the display!'],
  [/^PID-Profil (\d) aktiviert & gespeichert!$/, 'PID profile $1 activated & saved!'], [/^Rate-Profil (\d) aktiviert & gespeichert!$/, 'Rate profile $1 activated & saved!'], [/^Quad-GPS übernommen (.*)$/, 'Quad GPS copied $1'],
  [/^Übertrage: (.*)$/, (m, a) => 'Transferring: ' + T(a)], [/^Lade (BF_\d+)\.\.\.$/, 'Saving $1...'], [/^Gespeichert: (.*)$/, 'Saved: $1'], [/^Unvollstaendig \((\d+%)\) - FC nicht loeschen!$/, 'Incomplete ($1) - do not erase the FC!'],
  [/^Fehler: (.*)$/, (m, a) => 'Error: ' + T(a)], [/^SD nicht gemountet \((.*)\)\.$/, (m, a) => 'SD not mounted (' + T(a) + ').'], [/^(.*): kein FAT32!$/, '$1: not FAT32!'], [/^Format Fehler (.*)$/, 'Format error $1'],
  [/^Emotions-Dauer: (.*)$/, (m, a) => 'Emotion duration: ' + T(a)], [/^Lautstärke: (.*)$/, (m, a) => 'Volume: ' + T(a)], [/^Flashe Firmware (\d+%)$/, 'Flashing firmware $1'], [/^Lock-Fortschritt \(Ziel: (\d+) Sats\)$/, 'Lock progress (target: $1 sats)'],
  [/^Update\.(begin|end) fehlgeschlagen: (.*)$/, 'Update.$1 failed: $2'], [/^Flash-Schreibfehler: (.*)$/, 'Flash write error: $1']
];

let uiEn = false;

function T(s){
  if(!uiEn || !s) return s;
  const core = s.replace(/\s+/g, ' ').trim();
  if(!core) return s;
  const one = t => {
    if(Object.hasOwn(EN, t)) return EN[t];
    for(const [re, to] of EN_RULES) if(re.test(t)) return t.replace(re, to);
    return t;
  };
  let out = one(core);
  if(out === core && core.includes(' · ')) out = core.split(' · ').map(one).join(' · ');
  if(out === core) return s;
  return s.match(/^\s*/)[0] + out + s.match(/\s*$/)[0];
}

const i18nSrc = new WeakMap(); // text node -> { de, en }, to switch back without a reload
const I18N_ATTRS = ['title', 'placeholder'];

function trNode(n){
  if(n.nodeType === 3){
    if(n.parentElement && n.parentElement.closest('[data-raw],script,style')) return;
    const de = n.data, en = T(de);
    if(en !== de){ i18nSrc.set(n, { de, en }); n.data = en; }
  }else if(n.nodeType === 1){
    const w = document.createTreeWalker(n, NodeFilter.SHOW_TEXT), list = [];
    while(w.nextNode()) list.push(w.currentNode);
    list.forEach(trNode);
    [n, ...n.querySelectorAll('[title],[placeholder]')].forEach(trAttrs);
  }
}

function trAttrs(el){
  I18N_ATTRS.forEach(a => {
    const de = el.getAttribute(a), key = 'data-de-' + a;
    if(!de || el.hasAttribute(key)) return;
    el.setAttribute(key, de);
    el.setAttribute(a, T(de));
  });
}

const i18nWatch = new MutationObserver(ms => ms.forEach(m => {
  if(m.type === 'characterData') trNode(m.target);
  else m.addedNodes.forEach(trNode);
}));

function setUiLang(en){
  document.documentElement.lang = en ? 'en' : 'de';
  if(en === uiEn) return;
  uiEn = en;
  try{ localStorage.setItem('fbUiEn', en ? '1' : '0'); }catch(e){}
  i18nWatch.disconnect();
  document.querySelectorAll('[title],[placeholder]').forEach(el => I18N_ATTRS.forEach(a => {
    const key = 'data-de-' + a;
    if(!en && el.hasAttribute(key)){ el.setAttribute(a, el.getAttribute(key)); el.removeAttribute(key); }
  }));
  if(en){
    trNode(document.body);
    i18nWatch.observe(document.body, { childList:true, subtree:true, characterData:true });
  }else{
    const w = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
    while(w.nextNode()){
      const o = i18nSrc.get(w.currentNode);
      if(o && w.currentNode.data === o.en) w.currentNode.data = o.de;
    }
  }
}

// Best guess until the first status reply brings the device language
(() => {
  let saved = null;
  try{ saved = localStorage.getItem('fbUiEn'); }catch(e){}
  setUiLang(saved !== null ? saved === '1' : !(navigator.language || 'de').toLowerCase().startsWith('de'));
})();

/* ================= LIVE FIELDBUDDY WANDERING EYES ENGINE ================= */
const FieldBuddyEyes = (() => {
  const PAL = {
    normal:   { out:'#0B2E3A', mid:'#266E85', core:'#9AEFFF', mood:'FieldBuddy bereit',   cls:'c-ice' },
    charging: { out:'#072E16', mid:'#16803C', core:'#4ADE80', mood:'Lädt · Fröhlich!',    cls:'c-ok'  },
    grumpy:   { out:'#332302', mid:'#8A6208', core:'#FACC15', mood:'Akku niedrig (≤20%)', cls:'c-am'  },
    angry:    { out:'#380806', mid:'#8F1A14', core:'#FF3B30', mood:'Akku schwach (<10%)', cls:'c-rd'  },
    scared:   { out:'#2E0706', mid:'#7A1814', core:'#FF453A', mood:'Kritisch! (≤5%)',     cls:'c-rd'  }
  };
  const WIFI_PAL = {
    1: { ring:'#A855F7', dim:'#2E1065', mid:'#7E22CE', bright:'#E9D5FF' }, // Hotspot: Lila
    2: { ring:'#22C55E', dim:'#052E16', mid:'#16A34A', bright:'#BBF7D0' }, // Station: Grün
    3: { ring:'#F59E0B', dim:'#3B1D02', mid:'#B45309', bright:'#FDE68A' }  // Verbindet: Gelb
  };

  const BASE_PALS = [
    { out:'#0B2E3A', mid:'#266E85', core:'#9AEFFF' }, // 0: Eisblau
    { out:'#072E16', mid:'#16803C', core:'#4ADE80' }, // 1: Neon-Grün
    { out:'#26104A', mid:'#7E22CE', core:'#C084FC' }, // 2: Cyber-Lila
    { out:'#381A04', mid:'#B45309', core:'#FBBF24' }, // 3: Amber-Orange
    { out:'#450B23', mid:'#B81D5A', core:'#FF4D8D' }, // 4: Hot-Pink
    { out:'#1E2530', mid:'#78889C', core:'#F8FAFC' }  // 5: Reinweiß
  ];

  let batPct = 100, charging = false, fcConnected = false, fcLabel = '', wifiInd = 0, eyeStyle = 0;
  let eyeColor = 0, eyeSpeed = 1, emoteDurSec = 6, idleBatMode = 0, showWifiIcon = true, weatherEyesEnabled = true, batMoodEnabled = true;
  let weatherEffect = 0;
  let activeEmote = 0, emoteStart = 0, emoteUntil = 0, emotePerm = false;
  let otaMode = '', otaPct = 0, otaStart = 0, otaClearTimer = null;
  const EMOTE_NAMES = {
    1:'Fröhlich!', 2:'Zwinkert', 3:'Verliebt ♥', 4:'Wütend!',
    5:'Überrascht!', 6:'Ängstlich!', 7:'Müde...', 8:'Nachdenklich...'
  };
  let gx = 0, gy = 0, tx = 0, ty = 0;
  let open = 1, blinking = false, dblBlink = false, blinkStart = 0;
  let mood = 'normal';
  let thinkSide = 1; // +1 = squinting left / raised right, -1 = mirrored
  let lastT = performance.now();
  let nextGaze = lastT + 900, nextBlink = lastT + 1800;

  function rnd(min, max){ return min + Math.random() * (max - min); }

  function getTier(){
    if(!batMoodEnabled) return 'normal';
    if(charging) return 'charging';
    if(batPct < 0 || batPct > 20) return 'normal';
    if(batPct >= 10) return 'grumpy';
    if(batPct > 5) return 'angry';
    return 'scared';
  }

  function getNormalPal(){
    return BASE_PALS[(eyeColor >= 0 && eyeColor < BASE_PALS.length) ? eyeColor : 0];
  }

  function isThinking(tier){
    return fcConnected && tier !== 'scared';
  }

  function getLiveEmote(now){
    if(activeEmote > 0 && (emotePerm || now < emoteUntil)) return activeEmote;
    if(activeEmote > 0 && !emotePerm && now >= emoteUntil){
      activeEmote = 0;
      syncEmoteButtons(0);
    }
    return 0;
  }

  function setDurationLocal(sec){
    emoteDurSec = (sec === 0 || sec === 6 || sec === 15 || sec === 30) ? sec : 6;
    if(activeEmote > 0){
      emotePerm = (emoteDurSec === 0);
      emoteUntil = emotePerm ? 0 : (performance.now() + emoteDurSec * 1000);
    }
    syncDurButtons(emoteDurSec);
  }

  function getDuration(){ return emoteDurSec; }

  function triggerLocalEmote(id, customSec){
    const now = performance.now();
    if(typeof customSec === 'number') emoteDurSec = customSec;
    activeEmote = (id >= 1 && id <= 8) ? id : 0;
    emoteStart = now;
    emotePerm = (activeEmote > 0 && emoteDurSec === 0);
    emoteUntil = (activeEmote > 0 && !emotePerm) ? (now + emoteDurSec * 1000) : 0;
    syncEmoteButtons(activeEmote);
  }

  function setOtaState(mode, pct){
    const prev = otaMode;
    otaMode = mode || '';
    otaPct = Math.max(0, Math.min(100, Number(pct) || 0));
    if(otaMode !== prev) otaStart = performance.now();
    if(otaClearTimer){ clearTimeout(otaClearTimer); otaClearTimer = null; }
    if(otaMode === 'error'){
      otaClearTimer = setTimeout(() => { otaMode = ''; }, 4200);
    } else if(otaMode === 'done'){
      otaClearTimer = setTimeout(() => { otaMode = ''; }, 7000);
    }
    const sm = $('sideMood'), mm = $('mobMood');
    if(otaMode === 'flashing'){
      const t = 'Flashe Firmware ' + otaPct + '%';
      if(sm){ sm.textContent = t; sm.className = 'bot-mood c-cy'; }
      if(mm){ mm.textContent = t; mm.className = 'mob-bot-mood c-cy'; }
    } else if(otaMode === 'done'){
      const t = 'Update OK! Neustart...';
      if(sm){ sm.textContent = t; sm.className = 'bot-mood c-ok'; }
      if(mm){ mm.textContent = t; mm.className = 'mob-bot-mood c-ok'; }
    } else if(otaMode === 'error'){
      const t = 'Update Fehler!';
      if(sm){ sm.textContent = t; sm.className = 'bot-mood c-rd'; }
      if(mm){ mm.textContent = t; mm.className = 'mob-bot-mood c-rd'; }
    }
  }

  function setState(pct, chg, fcConn, fcName, wMode, wConn, sysObj, srvEmote, wxFx){
    const prevFc = fcConnected;
    batPct = (typeof pct === 'number') ? pct : 100;
    charging = !!chg;
    fcConnected = !!fcConn;
    fcLabel = fcName || '';
    if(wMode === 1) wifiInd = 1;
    else if(wMode === 2) wifiInd = wConn ? 2 : 3;
    else wifiInd = 0;
    weatherEffect = (typeof wxFx === 'number') ? wxFx : 0;
    if(sysObj){
      eyeStyle = (typeof sysObj.eyeStyle === 'number' && sysObj.eyeStyle >= 0 && sysObj.eyeStyle <= 6) ? sysObj.eyeStyle : 0;
      eyeColor = (typeof sysObj.eyeColor === 'number' && sysObj.eyeColor >= 0 && sysObj.eyeColor < 6) ? sysObj.eyeColor : 0;
      eyeSpeed = (typeof sysObj.eyeSpeed === 'number' && sysObj.eyeSpeed >= 0 && sysObj.eyeSpeed <= 2) ? sysObj.eyeSpeed : 1;
      emoteDurSec = (typeof sysObj.emoteDur === 'number') ? sysObj.emoteDur : 6;
      idleBatMode = (typeof sysObj.idleBat === 'number') ? sysObj.idleBat : 0;
      showWifiIcon = (sysObj.showWifi !== false);
      weatherEyesEnabled = (sysObj.weatherEyes !== false);
      batMoodEnabled = (sysObj.batMood !== false);
    }
    if(typeof srvEmote === 'number'){
      const now = performance.now();
      if(srvEmote > 0 && srvEmote !== activeEmote){
        activeEmote = srvEmote; emoteStart = now;
        emotePerm = (emoteDurSec === 0);
        emoteUntil = emotePerm ? 0 : (now + emoteDurSec * 1000);
        syncEmoteButtons(activeEmote);
      } else if(srvEmote === 0 && activeEmote > 0 && (now - emoteStart) > 1200){
        activeEmote = 0; emoteUntil = 0; emotePerm = false;
        syncEmoteButtons(0);
      }
    }
    if(fcConnected !== prevFc){
      nextGaze = performance.now() + 120;
    }

    if(!otaMode){
      const tier = getTier();
      const p = PAL[tier];
      const liveE = getLiveEmote(performance.now());
      let moodTxt = p.mood;
      if(liveE > 0 && EMOTE_NAMES[liveE]){
        moodTxt = EMOTE_NAMES[liveE];
      } else if(isThinking(tier)){
        moodTxt = 'Nachdenklich' + (fcLabel ? (' · ' + fcLabel) : ' (FC aktiv)');
      }
      const sm = $('sideMood'), mm = $('mobMood');
      if(sm){ sm.textContent = moodTxt; sm.className = 'bot-mood ' + p.cls; }
      if(mm){ mm.textContent = moodTxt; mm.className = 'mob-bot-mood ' + p.cls; }
    }
  }

  function scheduleGaze(now, tier){
    const r = Math.random() * 100;
    if(isThinking(tier)){
      // Thoughtful upward glances & slow pondering pauses
      if(r < 42){
        tx = rnd(-34, -18); ty = rnd(-28, -14); thinkSide = 1;
      } else if(r < 84){
        tx = rnd(18, 34); ty = rnd(-28, -14); thinkSide = -1;
      } else {
        tx = rnd(-10, 10); ty = rnd(-22, -10);
      }
      mood = 'normal';
      nextGaze = now + rnd(1800, 3800);
      return;
    }
    if(tier === 'charging'){
      if(r < 45){ tx = rnd(-10,10); ty = rnd(-10,4); mood = 'happy'; }
      else if(r < 72){ tx = rnd(-32,-14); ty = rnd(-14,6); mood = Math.random()<0.7?'happy':'normal'; }
      else{ tx = rnd(14,32); ty = rnd(-14,6); mood = Math.random()<0.7?'happy':'normal'; }
      nextGaze = now + rnd(1400, 3200);
      return;
    }
    if(tier === 'scared'){
      if(r < 38){ tx = rnd(-40,-18); ty = rnd(-4,18); }
      else if(r < 76){ tx = rnd(18,40); ty = rnd(-4,18); }
      else{ tx = rnd(-10,10); ty = rnd(6,20); }
      mood = 'normal';
      nextGaze = now + rnd(650, 1500);
      return;
    }
    if(r < 24){ tx = rnd(-44,-22); ty = rnd(-16,14); mood = (tier==='normal' && Math.random()<0.35)?'curious':'normal'; }
    else if(r < 48){ tx = rnd(22,44); ty = rnd(-16,14); mood = (tier==='normal' && Math.random()<0.35)?'curious':'normal'; }
    else if(r < 72){ tx = rnd(-8,8); ty = rnd(-8,8); mood = (tier==='normal' && Math.random()<0.22)?'happy':'normal'; }
    else if(r < 86){ tx = rnd(-30,30); ty = rnd(-26,-12); mood = 'normal'; }
    else{ tx = rnd(-26,26); ty = rnd(10,22); mood = 'normal'; }
    const waitBase = (tier === 'angry' ? rnd(900,2200) : rnd(1100,3200));
    nextGaze = now + waitBase * (eyeSpeed === 0 ? 1.65 : (eyeSpeed === 2 ? 0.62 : 1.0));
  }

  function roundRectPath(ctx, x, y, w, h, r){
    const rr = Math.min(r, w/2, h/2);
    ctx.beginPath();
    ctx.moveTo(x+rr, y);
    ctx.arcTo(x+w, y, x+w, y+h, rr);
    ctx.arcTo(x+w, y+h, x, y+h, rr);
    ctx.arcTo(x, y+h, x, y, rr);
    ctx.arcTo(x, y, x+w, y, rr);
    ctx.closePath();
  }

  function drawOneEye(ctx, cx, cy, w, h, tier, thinking, isRight){
    w = Math.max(8, w); h = Math.max(6, h);
    const r = Math.min(40, Math.min(w, h) / 2);
    const x = cx - w/2, y = cy - h/2;
    const isMat = (eyeStyle === 1 || eyeStyle === 6);
    const p = (isMat && (tier === 'angry' || tier === 'scared'))
      ? { out:'#3A0D02', mid:'#A82E06', core:'#FF4D14' }
      : (tier === 'normal' ? getNormalPal() : PAL[tier]);

    if(eyeStyle === 3){
      // Neon-Outline (Cyber-Visier / Holo)
      if(h > 18){
        ctx.fillStyle = p.out; roundRectPath(ctx, x-3, y-3, w+6, h+6, r+3); ctx.fill();
        ctx.fillStyle = p.core; roundRectPath(ctx, x, y, w, h, r); ctx.fill();
        if(w > 14 && h > 14){
          ctx.fillStyle = '#000'; roundRectPath(ctx, x+5, y+5, w-10, h-10, Math.max(2, r-5)); ctx.fill();
        }
        if(w > 24 && h > 28){
          ctx.strokeStyle = p.mid; ctx.lineWidth = 1.6;
          roundRectPath(ctx, x+10, y+10, w-20, h-20, Math.max(2, r-10)); ctx.stroke();
        }
        if(h > 50){
          ctx.fillStyle = p.mid; roundRectPath(ctx, cx-10, cy-2, 20, 4, 2); ctx.fill();
        }
      } else {
        ctx.fillStyle = p.core; roundRectPath(ctx, x, y, w, h, r); ctx.fill();
      }
    } else if(eyeStyle === 4){
      // FPV-Optik / Kamera-Blende (HUD)
      if(h > 30){
        const rad = Math.min(46, Math.min(w, h) / 2);
        ctx.fillStyle = p.out; ctx.beginPath(); ctx.arc(cx, cy, rad+3, 0, Math.PI*2); ctx.fill();
        ctx.fillStyle = p.core; ctx.beginPath(); ctx.arc(cx, cy, rad, 0, Math.PI*2); ctx.fill();
        ctx.fillStyle = '#000'; ctx.beginPath(); ctx.arc(cx, cy, rad-4, 0, Math.PI*2); ctx.fill();
        const innerR = rad * 0.64;
        if(innerR > 8){
          ctx.strokeStyle = p.mid; ctx.lineWidth = 1.5;
          ctx.beginPath(); ctx.arc(cx, cy, innerR, 0, Math.PI*2); ctx.stroke();
          ctx.fillStyle = p.core;
          ctx.fillRect(cx-1, cy-rad+2, 2, 7);
          ctx.fillRect(cx-1, cy+rad-9, 2, 7);
          ctx.fillRect(cx-rad+2, cy-1, 7, 2);
          ctx.fillRect(cx+rad-9, cy-1, 7, 2);
        }
        const ox = Math.max(-8, Math.min(8, gx * 0.16));
        const oy = Math.max(-6, Math.min(6, gy * 0.16));
        const coreR = (tier === 'scared') ? 7 : 11;
        ctx.fillStyle = p.out; ctx.beginPath(); ctx.arc(cx+ox, cy+oy, coreR+3, 0, Math.PI*2); ctx.fill();
        ctx.fillStyle = p.core; ctx.beginPath(); ctx.arc(cx+ox, cy+oy, coreR, 0, Math.PI*2); ctx.fill();
        ctx.fillStyle = '#000'; ctx.beginPath(); ctx.arc(cx+ox, cy+oy, coreR/2, 0, Math.PI*2); ctx.fill();
        ctx.fillStyle = '#FFF'; ctx.beginPath(); ctx.arc(cx+ox-5, cy+oy-5, 2.2, 0, Math.PI*2); ctx.fill();
      } else {
        ctx.fillStyle = p.mid; roundRectPath(ctx, x-2, y, w+4, h, r); ctx.fill();
        ctx.fillStyle = p.core; roundRectPath(ctx, x+2, y+1, w-4, Math.max(2, h-2), r); ctx.fill();
      }
    } else {
      if(h > 14){
        ctx.fillStyle = p.out; roundRectPath(ctx, x-3, y-3, w+6, h+6, r+3); ctx.fill();
        ctx.fillStyle = p.mid; roundRectPath(ctx, x-1, y-1, w+2, h+2, r+1); ctx.fill();
      }
      ctx.fillStyle = p.core; roundRectPath(ctx, x, y, w, h, r); ctx.fill();

      if(eyeStyle === 5 && h > 36){
        // Lebendige Pupillen (WALL-E / EVE-Stil)
        const maxOx = Math.max(0, w/2 - 22), maxOy = Math.max(0, h/2 - 24);
        const pox = Math.max(-maxOx, Math.min(maxOx, gx * 0.24));
        const poy = Math.max(-maxOy, Math.min(maxOy, gy * 0.20));
        let pRad = (tier === 'scared') ? 12 : ((tier === 'charging' || mood === 'happy') ? 20 : 18);
        pRad = Math.min(pRad, h/2 - 6);
        if(pRad >= 8){
          const pcx = cx + pox, pcy = cy + poy;
          ctx.fillStyle = p.mid; ctx.beginPath(); ctx.arc(pcx, pcy, pRad+2, 0, Math.PI*2); ctx.fill();
          ctx.fillStyle = '#000'; ctx.beginPath(); ctx.arc(pcx, pcy, pRad, 0, Math.PI*2); ctx.fill();
          ctx.fillStyle = p.out; ctx.beginPath(); ctx.arc(pcx+2, pcy+pRad/3, pRad/3, 0, Math.PI*2); ctx.fill();
          ctx.fillStyle = '#FFF';
          ctx.beginPath(); ctx.arc(pcx-pRad/3, pcy-pRad/3, pRad >= 16 ? 6 : 4, 0, Math.PI*2); ctx.fill();
          ctx.beginPath(); ctx.arc(pcx+pRad/3, pcy+pRad/3, 2.2, 0, Math.PI*2); ctx.fill();
        }
      }
    }

    if(h <= 32) return;
    ctx.fillStyle = '#000';

    if(thinking){
      // Pondering / "Hmm..." asymmetric eyelids: one eye half-squinted flat, other slightly raised/curious
      const squinted = (thinkSide > 0) ? !isRight : isRight;
      if(squinted){
        const topCut = h * 0.34;
        const botCut = h * 0.14;
        ctx.fillRect(x-4, y-4, w+8, topCut+4);
        ctx.fillRect(x-4, y+h-botCut, w+8, botCut+5);
      } else {
        // Gentle slight angled brow on the raised eye
        const innerDrop = h * 0.14;
        ctx.beginPath();
        if(!isRight){
          ctx.moveTo(x-4, y-4); ctx.lineTo(x+w+4, y-4); ctx.lineTo(x+w+4, y+innerDrop); ctx.lineTo(x-4, y+4);
        } else {
          ctx.moveTo(x-4, y-4); ctx.lineTo(x+w+4, y-4); ctx.lineTo(x+w+4, y+4); ctx.lineTo(x-4, y+innerDrop);
        }
        ctx.closePath(); ctx.fill();
      }
      return;
    }

    if(tier === 'charging'){
      if(h > 46){
        const lift = (mood === 'happy') ? 34 : 24;
        const cutR = w/2 + 12;
        ctx.beginPath(); ctx.arc(cx, y + h + cutR - lift, cutR, 0, Math.PI*2); ctx.fill();
      }
    } else if(tier === 'grumpy' || tier === 'angry'){
      const outerDrop = (tier === 'angry') ? h/9 : h/14;
      const innerCut  = (tier === 'angry') ? h*0.42 : h*0.27;
      ctx.fillRect(x-4, y-4, w+8, outerDrop+4);
      ctx.beginPath();
      if(!isRight){
        ctx.moveTo(x-4, y+outerDrop); ctx.lineTo(x+w+4, y+outerDrop); ctx.lineTo(x+w+4, y+innerCut);
      } else {
        ctx.moveTo(x-4, y+outerDrop); ctx.lineTo(x+w+4, y+outerDrop); ctx.lineTo(x-4, y+innerCut);
      }
      ctx.closePath(); ctx.fill();
      if(tier === 'angry'){
        const botCut = h/11;
        ctx.fillRect(x-4, y+h-botCut, w+8, botCut+5);
      }
    } else if(tier === 'scared'){
      const outerCut = h * 0.34;
      ctx.beginPath();
      if(!isRight){
        ctx.moveTo(x-4, y-4); ctx.lineTo(x+w+4, y-4); ctx.lineTo(x-4, y+outerCut);
      } else {
        ctx.moveTo(x-4, y-4); ctx.lineTo(x+w+4, y-4); ctx.lineTo(x+w+4, y+outerCut);
      }
      ctx.closePath(); ctx.fill();
    } else if(mood === 'happy' && h > 50){
      const cutR = w/2 + 12;
      ctx.beginPath(); ctx.arc(cx, y + h + cutR - 26, cutR, 0, Math.PI*2); ctx.fill();
    }
  }

  function drawWifiWaves(ctx, cx, cy, now){
    const wp = WIFI_PAL[wifiInd];
    if(!wp) return;
    const period = (wifiInd === 3) ? 1000 : 1800;
    const phase = (now % period) / period;
    const shade = (idxNorm) => {
      let d = phase - idxNorm;
      if(d < 0) d += 1;
      if(d < 0.22) return wp.bright;
      if(d < 0.50) return wp.ring;
      if(d < 0.75) return wp.mid;
      return wp.dim;
    };
    ctx.save();
    ctx.fillStyle = shade(0.0);
    ctx.beginPath(); ctx.arc(cx, cy, 3.2, 0, Math.PI*2); ctx.fill();
    ctx.lineCap = 'round';
    ctx.lineWidth = 3.2;
    const arcs = [
      { r: 9.5,  a0: -Math.PI*0.72, a1: -Math.PI*0.28, p: 0.18 },
      { r: 17.5, a0: -Math.PI*0.74, a1: -Math.PI*0.26, p: 0.36 },
      { r: 25.5, a0: -Math.PI*0.76, a1: -Math.PI*0.24, p: 0.54 }
    ];
    arcs.forEach(a => {
      ctx.strokeStyle = shade(a.p);
      ctx.beginPath(); ctx.arc(cx, cy, a.r, a.a0, a.a1); ctx.stroke();
    });
    ctx.restore();
  }

  function drawHeart(ctx, cx, cy, sc, col){
    const r = sc * 0.54, dx = sc * 0.46, ly = cy - sc * 0.22;
    ctx.fillStyle = col;
    ctx.beginPath();
    ctx.arc(cx - dx, ly, r, 0, Math.PI * 2);
    ctx.arc(cx + dx, ly, r, 0, Math.PI * 2);
    ctx.fill();
    ctx.beginPath();
    ctx.moveTo(cx - sc * 0.96, ly + r * 0.33);
    ctx.lineTo(cx + sc * 0.96, ly + r * 0.33);
    ctx.lineTo(cx, cy + sc * 0.92);
    ctx.closePath();
    ctx.fill();
  }

  function drawHappyArc(ctx, cx, cy, p){
    const rOuter = 38, rCut = 37;
    ctx.fillStyle = p.out; ctx.beginPath(); ctx.arc(cx, cy, rOuter+2, 0, Math.PI*2); ctx.fill();
    ctx.fillStyle = p.mid; ctx.beginPath(); ctx.arc(cx, cy, rOuter, 0, Math.PI*2); ctx.fill();
    ctx.fillStyle = p.core; ctx.beginPath(); ctx.arc(cx, cy, rOuter-2, 0, Math.PI*2); ctx.fill();
    ctx.fillStyle = '#000';
    ctx.beginPath(); ctx.arc(cx, cy + 12, rCut, 0, Math.PI*2); ctx.fill();
    ctx.fillRect(cx - rOuter - 4, cy + 6, (rOuter + 4) * 2, rOuter + 6);
  }

  function drawEmoteCanvas(ctx, now, emo, hasWifi){
    const el = now - emoteStart;
    const tSec = el * 0.001;
    const baseCy = hasWifi ? 136 : 124;
    const lcx = 160 - 49, rcx = 160 + 49;

    if(emo === 1){
      const b = Math.sin(tSec * 6.0) * 6;
      const oldMood = mood; mood = 'happy';
      drawOneEye(ctx, lcx, baseCy + b, 88, 118, 'charging', false, false);
      drawOneEye(ctx, rcx, baseCy + b, 88, 118, 'charging', false, true);
      mood = oldMood;
    } else if(emo === 2){
      const cyc = el % 1400;
      const wink = (cyc >= 220 && cyc < 760);
      const ox = wink ? 8 : 0, oy = wink ? -4 : 0;
      const oldMood = mood; mood = wink ? 'happy' : 'normal';
      drawOneEye(ctx, lcx + ox, baseCy + oy, 84, 122, 'normal', false, false);
      if(wink) drawHappyArc(ctx, rcx + ox, baseCy + oy + 10, PAL.normal);
      else drawOneEye(ctx, rcx + ox, baseCy + oy, 84, 122, 'normal', false, true);
      mood = oldMood;
    } else if(emo === 3){
      const beat = (tSec * 1.4) % 1;
      let pulse = 0;
      if(beat < 0.16) pulse = Math.sin((beat / 0.16) * Math.PI);
      else if(beat >= 0.22 && beat < 0.36) pulse = 0.65 * Math.sin(((beat - 0.22) / 0.14) * Math.PI);
      const sc = 36 + pulse * 7;
      const hCy = baseCy + Math.sin(tSec * 3.2) * 3 - 4;
      [lcx, rcx].forEach(cx => {
        drawHeart(ctx, cx, hCy, sc + 4, '#450B23');
        drawHeart(ctx, cx, hCy, sc + 2, '#B81D5A');
        drawHeart(ctx, cx, hCy, sc,     '#FF4D8D');
        ctx.fillStyle = '#FFD6E7';
        ctx.beginPath(); ctx.arc(cx - sc * 0.44, hCy - sc * 0.26, 4, 0, Math.PI * 2); ctx.fill();
      });
    } else if(emo === 4){
      const ox = Math.sin(tSec * 2.1) * 10 + Math.sin(tSec * 28.0) * 1.6;
      drawOneEye(ctx, lcx + ox, baseCy + 2, 84, 106, 'angry', false, false);
      drawOneEye(ctx, rcx + ox, baseCy + 2, 84, 106, 'angry', false, true);
    } else if(emo === 5){
      const pop = (el < 260) ? (0.65 + 0.50 * Math.sin((el / 260) * 2.2)) : 1.0;
      const w = 94 * pop, h = 134 * pop, gy2 = -6 + Math.sin(tSec * 4.5) * 2;
      drawOneEye(ctx, lcx, baseCy + gy2, w, h, 'normal', false, false);
      drawOneEye(ctx, rcx, baseCy + gy2, w, h, 'normal', false, true);
      if(eyeStyle !== 3 && eyeStyle !== 4){
        [lcx, rcx].forEach(cx => {
          ctx.fillStyle = '#000'; ctx.beginPath(); ctx.arc(cx, baseCy + gy2, 10, 0, Math.PI * 2); ctx.fill();
          ctx.fillStyle = '#FFF'; ctx.beginPath(); ctx.arc(cx - 4, baseCy + gy2 - 4, 3, 0, Math.PI * 2); ctx.fill();
        });
      }
    } else if(emo === 6){
      const ox = Math.sin(tSec * 3.4) * 16 + Math.sin(tSec * 48.0) * 2.8;
      const oy = 6 + Math.cos(tSec * 58.0) * 1.4;
      drawOneEye(ctx, lcx + ox, baseCy + oy, 76, 106, 'scared', false, false);
      drawOneEye(ctx, rcx + ox, baseCy + oy, 76, 106, 'scared', false, true);
    } else if(emo === 7){
      const sway = Math.sin(tSec * 1.6);
      const droop = 0.44 + 0.16 * (0.5 + 0.5 * sway);
      const oy = 8 + sway * 4, h = 106;
      drawOneEye(ctx, lcx, baseCy + oy, 84, h, 'normal', false, false);
      drawOneEye(ctx, rcx, baseCy + oy, 84, h, 'normal', false, true);
      ctx.fillStyle = '#000';
      ctx.fillRect(lcx - 48, baseCy + oy - h/2 - 6, 96, h * droop + 6);
      ctx.fillRect(rcx - 48, baseCy + oy - h/2 - 6, 96, h * droop + 6);
      const zp = (tSec * 0.45) % 1;
      ctx.fillStyle = (zp < 0.72) ? PAL.normal.mid : PAL.normal.out;
      ctx.font = 'bold 26px system-ui, sans-serif'; ctx.textAlign = 'center';
      ctx.fillText('z', rcx + 30 + zp * 28, baseCy - 18 - zp * 52);
    } else if(emo === 8){
      const ox = 16 + Math.sin(tSec * 1.2) * 8, oy = -10 + Math.cos(tSec * 1.5) * 3;
      const oldSide = thinkSide; thinkSide = 1;
      drawOneEye(ctx, lcx + ox, baseCy + oy, 80, 114, 'normal', true, false);
      drawOneEye(ctx, rcx + ox, baseCy + oy, 80, 120, 'normal', true, true);
      thinkSide = oldSide;
      for(let i = 0; i < 3; i++){
        const a = 0.25 + 0.75 * (0.5 + 0.5 * Math.sin(tSec * 4.5 - i * 0.85));
        ctx.save(); ctx.globalAlpha = a; ctx.fillStyle = PAL.normal.core;
        ctx.beginPath(); ctx.arc(262 + i * 14, 24 - i * 3, 3.2 + i * 1.1, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    }
  }

  function drawWeatherOverlay(ctx, now, lcx, rcx, ecy, ew, eh){
    if(weatherEffect === 1){
      const gw = ew + 16, gh = (eh > 64) ? 58 : (eh > 32 ? eh - 6 : 26);
      const gy2 = ecy - (eh / 3) - 6, lx = lcx - gw / 2, rx = rcx - gw / 2;
      ctx.fillStyle = '#FACC15';
      ctx.fillRect(lx + gw - 2, gy2 + 12, (rx - (lx + gw)) + 4, 6);
      ctx.fillRect(lx - 18, gy2 + 10, 20, 5);
      ctx.fillRect(rx + gw - 2, gy2 + 10, 20, 5);
      [lx, rx].forEach(x => {
        ctx.fillStyle = '#FACC15'; roundRectPath(ctx, x, gy2, gw, gh, 12); ctx.fill();
        ctx.fillStyle = '#0B1522'; roundRectPath(ctx, x+3, gy2+3, gw-6, gh-6, 10); ctx.fill();
        ctx.strokeStyle = '#38BDF8'; ctx.lineWidth = 1.4;
        roundRectPath(ctx, x+4, gy2+4, gw-8, gh-8, 9); ctx.stroke();
        const cyc = now % 4200;
        const shift = (cyc < 900) ? ((cyc * (gw - 24)) / 900) : 16;
        const sx = x + 10 + shift;
        if(sx + 10 < x + gw - 6){
          ctx.strokeStyle = '#FFF'; ctx.lineWidth = 2;
          ctx.beginPath(); ctx.moveTo(sx+8, gy2+7); ctx.lineTo(sx, gy2+gh-9); ctx.stroke();
          ctx.strokeStyle = '#7DD3FC'; ctx.lineWidth = 1.2;
          ctx.beginPath(); ctx.moveTo(sx+14, gy2+7); ctx.lineTo(sx+7, gy2+gh-9); ctx.stroke();
        }
      });
    } else if(weatherEffect === 2 || weatherEffect === 3){
      const t = now / 16;
      for(let i = 0; i < 14; i++){
        const baseX = (i * 25 + 11) % 320;
        const spd = 4 + (i % 3);
        const y = ((t * spd + i * 37) % 260) - 16;
        const x = (baseX - y / 6 + 320) % 320;
        const len = 10 + (i % 3) * 4;
        ctx.strokeStyle = (i % 2 === 0) ? '#38BDF8' : '#0284C7';
        ctx.lineWidth = 2;
        ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x - 3, y + len); ctx.stroke();
      }
      if(weatherEffect === 3){
        const cyc = now % 4600;
        if(cyc < 160 || (cyc >= 230 && cyc < 320)){
          const bx = (Math.floor(now / 4600) % 2 === 0) ? 44 : 272;
          ctx.strokeStyle = (cyc < 160) ? '#FEF08A' : '#FACC15';
          ctx.lineWidth = 2.6;
          ctx.beginPath();
          ctx.moveTo(bx, 6); ctx.lineTo(bx - 10, 34); ctx.lineTo(bx + 4, 34); ctx.lineTo(bx - 12, 68);
          ctx.stroke();
        }
      }
    } else if(weatherEffect === 4){
      const tf = now * 0.001;
      for(let i = 0; i < 16; i++){
        const spd = 22 + (i % 4) * 8;
        const y = ((tf * spd + i * 23) % 246) - 4;
        const sway = Math.sin(tf * (1.4 + (i % 3) * 0.4) + i) * 10;
        const x = ((i * 21 + 9) % 310) + 5 + sway;
        ctx.fillStyle = (i % 2 === 0) ? '#F8FAFC' : '#BAE6FD';
        ctx.beginPath(); ctx.arc(x, y, (i % 3 === 0) ? 3 : 2, 0, Math.PI * 2); ctx.fill();
      }
    } else if(weatherEffect === 5){
      const t = now / 10;
      const ys = [20, 44, 72, 178, 198, 218, 32, 208];
      for(let i = 0; i < ys.length; i++){
        const spd = 5 + (i % 3) * 2, len = 34 + (i % 3) * 18;
        const x = ((t * spd + i * 67) % 390) - len;
        ctx.fillStyle = (i % 2 === 0) ? '#7DD3FC' : '#38BDF8';
        ctx.fillRect(x, ys[i], len, 2);
      }
    }
  }

  function drawOtaCanvas(ctx, now){
    const tSec = now * 0.001;
    const lcx0 = 160 - 48, rcx0 = 160 + 48;

    if(otaMode === 'error'){
      const shX = Math.sin(tSec * 42) * 5.0;
      const shY = Math.cos(tSec * 52) * 2.0;
      drawOneEye(ctx, lcx0 + shX, 108 + shY, 76, 98, 'scared', false, false);
      drawOneEye(ctx, rcx0 + shX, 108 + shY, 76, 98, 'scared', false, true);
      ctx.fillStyle = '#EF4444';
      ctx.font = 'bold 16px system-ui, sans-serif';
      ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
      ctx.fillText(T('UPDATE FEHLER'), 160, 206);
      return;
    }

    if(otaMode === 'done'){
      const bounce = Math.sin(tSec * 9.0) * 6.0;
      const oldMood = mood; mood = 'happy';
      drawOneEye(ctx, lcx0, 104 + bounce, 86, 110, 'charging', false, false);
      drawOneEye(ctx, rcx0, 104 + bounce, 86, 110, 'charging', false, true);
      mood = oldMood;

      // Celebration sparkles around the happy eyes
      const spCols = ['#4ADE80', '#FEF08A', '#8CE8FF', '#FFFFFF'];
      for(let i = 0; i < 8; i++){
        const ang = tSec * 2.4 + i * (Math.PI / 4);
        const rad = 84 + Math.sin(tSec * 5 + i * 1.3) * 14;
        const sx = 160 + Math.cos(ang) * (rad * 1.25);
        const sy = 104 + Math.sin(ang) * (rad * 0.68);
        const pulse = 0.4 + 0.6 * (0.5 + 0.5 * Math.sin(tSec * 8 + i * 1.7));
        const r = 3.5 + pulse * 4.5;
        ctx.save();
        ctx.globalAlpha = pulse;
        ctx.fillStyle = spCols[i % spCols.length];
        ctx.beginPath();
        ctx.moveTo(sx, sy - r); ctx.lineTo(sx + r * 0.35, sy - r * 0.35);
        ctx.lineTo(sx + r, sy); ctx.lineTo(sx + r * 0.35, sy + r * 0.35);
        ctx.lineTo(sx, sy + r); ctx.lineTo(sx - r * 0.35, sy + r * 0.35);
        ctx.lineTo(sx - r, sy); ctx.lineTo(sx - r * 0.35, sy - r * 0.35);
        ctx.closePath(); ctx.fill();
        ctx.restore();
      }
      ctx.fillStyle = '#4ADE80';
      ctx.font = 'bold 16px system-ui, sans-serif';
      ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
      ctx.fillText('UPDATE OK!', 160, 206);
      return;
    }

    // 'flashing': falling cyan/purple data packets + curious progress-tracking eyes
    const sparkCols = ['#38BDF8', '#A78BFA', '#8CE8FF'];
    for(let i = 0; i < 14; i++){
      const spd = 95 + (i % 4) * 32;
      const sy = ((tSec * spd + i * 29) % 196) - 14;
      const sx = 18 + ((i * 23 + 11) % 284);
      const len = 8 + (i % 3) * 5;
      ctx.fillStyle = sparkCols[i % sparkCols.length];
      ctx.globalAlpha = 0.55;
      roundRectPath(ctx, sx, sy, 3, len, 1.5); ctx.fill();
    }
    ctx.globalAlpha = 1.0;

    // Eyes track the progress bar fill tip from left to right
    const trackX = -32 + (otaPct / 100) * 64;
    const trackY = 12 + Math.sin(tSec * 5.2) * 3.5;
    const cyc = now % 2900;
    let otaOpen = 1.0;
    if(cyc < 70) otaOpen = 1.0 - 0.9 * (cyc / 70);
    else if(cyc < 110) otaOpen = 0.1;
    else if(cyc < 190) otaOpen = 0.1 + 0.9 * ((cyc - 110) / 80);

    const pan = trackX / 42;
    const lw = 76 * (1 - pan * 0.06);
    const rw = 76 * (1 + pan * 0.06);
    const lh = 96 * (1 - pan * 0.04 + (pan < -0.15 ? 0.07 : 0)) * otaOpen;
    const rh = 96 * (1 + pan * 0.04 + (pan > 0.15 ? 0.07 : 0)) * otaOpen;
    const oldMood = mood; mood = 'curious';
    drawOneEye(ctx, lcx0 + trackX, 96 + trackY, lw, lh, 'normal', false, false);
    drawOneEye(ctx, rcx0 + trackX, 96 + trackY, rw, rh, 'normal', false, true);
    mood = oldMood;

    // Progress bar + % label
    const bx = 36, by = 180, bw = 248, bh = 14;
    ctx.fillStyle = '#0F172A';
    roundRectPath(ctx, bx, by, bw, bh, 7); ctx.fill();
    ctx.strokeStyle = '#334155'; ctx.lineWidth = 1.5;
    roundRectPath(ctx, bx, by, bw, bh, 7); ctx.stroke();

    const fw = Math.max(10, Math.round((bw - 4) * (otaPct / 100)));
    const grad = ctx.createLinearGradient(bx, by, bx + bw, by);
    grad.addColorStop(0, '#38BDF8'); grad.addColorStop(1, '#A78BFA');
    ctx.fillStyle = grad;
    roundRectPath(ctx, bx + 2, by + 2, fw, bh - 4, 5); ctx.fill();

    // Bright scanning highlight at tip
    ctx.fillStyle = '#E0F2FE';
    ctx.beginPath(); ctx.arc(bx + 2 + fw - 3, by + bh / 2, 4, 0, Math.PI * 2); ctx.fill();

    ctx.fillStyle = '#8CE8FF';
    ctx.font = 'bold 14px system-ui, sans-serif';
    ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
    ctx.fillText('FLASHING · ' + otaPct + '%', 160, 214);
  }

  function renderToCanvas(canvas, now, tier){
    if(!canvas || canvas.offsetParent === null) return;
    const ctx = canvas.getContext('2d');
    ctx.fillStyle = '#000';
    ctx.fillRect(0, 0, 320, 240);

    const hasWifi = showWifiIcon && wifiInd > 0;
    const liveE = getLiveEmote(now);

    if(otaMode){
      drawOtaCanvas(ctx, now);
    } else if(liveE > 0){
      drawEmoteCanvas(ctx, now, liveE, hasWifi);
      if(hasWifi) drawWifiWaves(ctx, 160, 42, now);
    } else {
      const thinking = isThinking(tier);
      const bFreq = (tier === 'charging' && !thinking) ? 0.0036 : (thinking ? 0.0018 : 0.0022);
      const bAmp  = (tier === 'charging' && !thinking) ? 4.2 : 2.5;
      const breathY = Math.sin(now * bFreq) * bAmp;
      const shX = (tier === 'scared') ? Math.sin(now * 0.048) * 2.0 : 0;
      const shY = (tier === 'scared') ? Math.cos(now * 0.061) * 1.1 : 0;

      const pan = gx / 44;
      let wSc = 1, hSc = 1;
      if(thinking){ wSc = 0.96; hSc = 0.94; }
      else if(tier === 'charging'){ wSc = 1.04; hSc = 0.96; }
      else if(tier === 'grumpy'){ hSc = 0.90; }
      else if(tier === 'angry'){ hSc = 0.82; }
      else if(tier === 'scared'){ wSc = 0.90; hSc = 0.86; }

      const lw = 84 * wSc * (1 - pan * 0.07);
      const rw = 84 * wSc * (1 + pan * 0.07);
      let lhs = hSc * (1 - pan * 0.05), rhs = hSc * (1 + pan * 0.05);
      if(thinking){
        if(thinkSide > 0) rhs += 0.06; else lhs += 0.06;
      } else if(tier === 'normal' && mood === 'curious'){
        if(pan > 0.2) rhs += 0.08; else if(pan < -0.2) lhs += 0.08;
      }

      const baseCy  = hasWifi ? 136 : 124;
      const effGy   = hasWifi ? Math.max(-14, gy + breathY + shY) : (gy + breathY + shY);

      const lcx = 160 - 49 + gx + shX;
      const rcx = 160 + 49 + gx + shX;
      const ecy = baseCy + effGy;

      drawOneEye(ctx, lcx, ecy, lw, 122 * lhs * open, tier, thinking, false);
      drawOneEye(ctx, rcx, ecy, rw, 122 * rhs * open, tier, thinking, true);
      if(weatherEyesEnabled && weatherEffect > 0 && tier !== 'scared'){
        drawWeatherOverlay(ctx, now, lcx, rcx, ecy, (lw + rw) / 2, 122 * ((lhs + rhs) / 2) * open);
      }
      if(hasWifi) drawWifiWaves(ctx, 160 + gx / 3, 42, now);

      // Subtle animated thought dots (• • •) in top corner when thinking (FC connected)
      if(thinking){
        const p = PAL[tier];
        const baseX = (thinkSide > 0) ? 262 : 28;
        for(let i = 0; i < 3; i++){
          const phase = (now * 0.0042 - i * 0.85);
          const alpha = 0.25 + 0.75 * (0.5 + 0.5 * Math.sin(phase));
          const rDot = 3.2 + i * 1.1;
          ctx.save();
          ctx.globalAlpha = alpha;
          ctx.fillStyle = p.core;
          ctx.beginPath();
          ctx.arc(baseX + i * 14, 24 - i * 3, rDot, 0, Math.PI * 2);
          ctx.fill();
          ctx.restore();
        }
      }
    }

    // Optional post-processing passes (LED-Matrix / Dot-Matrix / CRT-FPV / FPV-HUD)
    if(eyeStyle === 1 || eyeStyle === 6){
      const roundDots = (eyeStyle === 6);
      const img = ctx.getImageData(0, 0, 320, 240).data;
      ctx.fillStyle = '#000';
      ctx.fillRect(0, 0, 320, 240);
      const sdx = [5, 2, 7, 2, 7], sdy = [5, 2, 2, 7, 7];
      for(let gy2 = 0; gy2 < 24; gy2++){
        const oy = gy2 * 10;
        for(let gx2 = 0; gx2 < 32; gx2++){
          const ox = gx2 * 10;
          let lit = 0, br = 0, bg = 0, bb = 0, blum = 0;
          for(let s = 0; s < 5; s++){
            const off = ((oy + sdy[s]) * 320 + (ox + sdx[s])) * 4;
            const r = img[off], g = img[off+1], b = img[off+2];
            const lum = r + g + b;
            if(lum > 48){
              lit++;
              if(lum > blum){ blum = lum; br = r; bg = g; bb = b; }
            }
          }
          if(lit === 0){
            ctx.fillStyle = '#090C11';
            if(roundDots){ ctx.beginPath(); ctx.arc(ox+5, oy+5, 3, 0, Math.PI*2); ctx.fill(); }
            else { roundRectPath(ctx, ox+1, oy+1, 8, 8, 2); ctx.fill(); }
          } else {
            const sc = (lit === 1) ? 0.45 : (lit === 2 ? 0.74 : 1.0);
            const cr = Math.round(br * sc), cg = Math.round(bg * sc), cb = Math.round(bb * sc);
            ctx.fillStyle = 'rgb(' + cr + ',' + cg + ',' + cb + ')';
            if(roundDots){
              ctx.beginPath(); ctx.arc(ox+5, oy+5, 4, 0, Math.PI*2); ctx.fill();
              if(lit >= 3){
                const hr = Math.round(cr + (255 - cr) * 0.38);
                const hg = Math.round(cg + (255 - cg) * 0.38);
                const hb = Math.round(cb + (255 - cb) * 0.38);
                ctx.fillStyle = 'rgb(' + hr + ',' + hg + ',' + hb + ')';
                ctx.beginPath(); ctx.arc(ox+5, oy+5, 2, 0, Math.PI*2); ctx.fill();
              }
            } else {
              roundRectPath(ctx, ox+1, oy+1, 8, 8, 2); ctx.fill();
              if(lit >= 3){
                const hr = Math.round(cr + (255 - cr) * 0.35);
                const hg = Math.round(cg + (255 - cg) * 0.35);
                const hb = Math.round(cb + (255 - cb) * 0.35);
                ctx.fillStyle = 'rgb(' + hr + ',' + hg + ',' + hb + ')';
                roundRectPath(ctx, ox+3, oy+3, 4, 4, 1); ctx.fill();
              }
            }
          }
        }
      }
    } else if(eyeStyle === 2){
      // CRT-FPV scanlines + subtle rolling sync & analog static flicker
      ctx.fillStyle = 'rgba(0,0,0,0.72)';
      for(let y2 = 0; y2 < 240; y2 += 3) ctx.fillRect(0, y2, 320, 1);
      const rollY = Math.floor((now / 18) % 240);
      ctx.fillStyle = 'rgba(56,189,248,0.14)';
      ctx.fillRect(0, rollY, 320, 2);
      if((now % 4200) < 90){
        const by = 48 + Math.floor((now / 7) % 140);
        ctx.fillStyle = 'rgba(140,232,255,0.22)'; ctx.fillRect(0, by, 320, 2);
        ctx.fillStyle = '#000'; ctx.fillRect(0, by+4, 320, 2);
      }
      ctx.strokeStyle = '#0C151D'; ctx.lineWidth = 3;
      roundRectPath(ctx, 1, 1, 318, 238, 16); ctx.stroke();
    } else if(eyeStyle === 4){
      // FPV-HUD OSD corner brackets
      const p = PAL[tier];
      ctx.strokeStyle = p.mid; ctx.lineWidth = 2;
      const L = 18;
      ctx.beginPath();
      ctx.moveTo(8, 8+L); ctx.lineTo(8, 8); ctx.lineTo(8+L, 8);
      ctx.moveTo(312-L, 8); ctx.lineTo(312, 8); ctx.lineTo(312, 8+L);
      ctx.moveTo(8, 232-L); ctx.lineTo(8, 232); ctx.lineTo(8+L, 232);
      ctx.moveTo(312-L, 232); ctx.lineTo(312, 232); ctx.lineTo(312, 232-L);
      ctx.stroke();
      ctx.fillStyle = p.out;
      ctx.fillRect(8, 119, 8, 2); ctx.fillRect(304, 119, 8, 2);
    }

    // Idle battery % overlay (respects idleBatMode: 0=only <=5%, 1=always, 2=off)
    const isCritBat = (!charging && batPct >= 0 && batPct <= 5);
    if(!otaMode && batPct >= 0 && idleBatMode !== 2 && (idleBatMode === 1 || isCritBat)){
      const txt = (charging && idleBatMode === 1) ? ('+' + batPct + '%') : (batPct + '%');
      let col = getNormalPal().mid;
      if(isCritBat) col = (Math.floor(now / 450) % 2 === 0) ? '#FF453A' : '#7A1814';
      else if(charging) col = '#4ADE80';
      else if(batPct <= 20) col = '#FACC15';
      ctx.fillStyle = col;
      ctx.font = 'bold 20px system-ui, sans-serif';
      ctx.textAlign = 'right';
      ctx.textBaseline = 'top';
      ctx.fillText(txt, 310, 8);
    }
  }

  function tick(now){
    const tier = getTier();
    let dt = (now - lastT) / 1000;
    if(dt < 0.001) dt = 0.001; if(dt > 0.1) dt = 0.1;
    lastT = now;

    if(now >= nextGaze) scheduleGaze(now, tier);
    let spd = (tier === 'scared') ? 15.0 : (isThinking(tier) ? 7.5 : 11.5);
    if(eyeSpeed === 0) spd *= 0.65;
    else if(eyeSpeed === 2) spd *= 1.38;
    const a = 1 - Math.exp(-spd * dt);
    gx += (tx - gx) * a;
    gy += (ty - gy) * a;

    if(!blinking && now >= nextBlink){
      blinking = true; blinkStart = now;
      if(!dblBlink && Math.random() < (tier === 'scared' ? 0.4 : 0.2)) dblBlink = true;
    }
    if(blinking){
      const el = now - blinkStart;
      if(el < 75){ const t = el/75; open = 1 - 0.94*t*t; }
      else if(el < 105){ open = 0.06; }
      else if(el < 200){ const t = (el-105)/95; open = 0.06 + 0.94*(1 - (1-t)*(1-t)); }
      else{
        open = 1; blinking = false;
        if(dblBlink){ dblBlink = false; nextBlink = now + 130; }
        else{ nextBlink = now + (tier === 'scared' ? rnd(1200,2800) : rnd(2400,5600)); }
      }
    } else { open = 1; }

    renderToCanvas($('eyesSide'), now, tier);
    renderToCanvas($('eyesMob'),  now, tier);
    renderToCanvas($('eyesFull'), now, tier);

    const hintEl = $('eyesModalHint');
    if(hintEl && $('eyesModal') && $('eyesModal').classList.contains('open')){
      const liveE = getLiveEmote(now);
      if(liveE > 0 && EMOTE_NAMES[liveE]){
        const rem = emotePerm ? '∞' : (Math.max(1, Math.ceil((emoteUntil - now) / 1000)) + ' s');
        hintEl.textContent = EMOTE_NAMES[liveE] + ' · ' + rem + ' · Hintergrund tippen zum Schließen';
      } else {
        hintEl.textContent = 'FieldBuddy · Hintergrund tippen zum Schließen';
      }
    }
    requestAnimationFrame(tick);
  }

  requestAnimationFrame(tick);
  return { setState, setOtaState, triggerLocalEmote, setDurationLocal, getDuration };
})();

function syncEmoteButtons(activeId){
  document.querySelectorAll('.emo-btn').forEach(b => {
    const id = Number(b.dataset.emo);
    b.classList.toggle('active', activeId > 0 && id === activeId);
  });
}

function syncDurButtons(sec){
  document.querySelectorAll('.dur-btn').forEach(b => {
    b.classList.toggle('active', Number(b.dataset.dur) === sec);
  });
  setSelectSafe('selEmoteDur', sec);
}

async function setEmoteDur(sec){
  FieldBuddyEyes.setDurationLocal(sec);
  try{
    await fetch('/api/settings/system?emoteDur=' + encodeURIComponent(sec), {method:'POST'});
    showToast(sec === 0 ? 'Emotions-Dauer: Dauerhaft' : ('Emotions-Dauer: ' + sec + ' s'), 'ok');
  }catch(e){}
}

async function triggerEmote(id){
  const dur = FieldBuddyEyes.getDuration();
  FieldBuddyEyes.triggerLocalEmote(id, dur);
  try{
    const r = await fetch('/api/eyes/emote?id=' + encodeURIComponent(id) + '&dur=' + encodeURIComponent(dur), {method:'POST'});
    if(!r.ok) showToast(await r.text(), 'err');
  }catch(e){}
}

/* ================= LIVE TELEMETRY & CONTROLS ================= */
// FieldBuddy has no time source of its own in hotspot mode: hand over the browser's local time
let clockSynced = false;
function syncClock(){
  if(clockSynced) return;
  clockSynced = true;
  const local = Math.floor(Date.now() / 1000) - new Date().getTimezoneOffset() * 60;
  fetch('/api/time?local=' + local, {method:'POST'}).catch(() => { clockSynced = false; });
}

async function refresh(){
  try{
    const r = await fetch('/api/status');
    const s = await r.json();
    st = s;
    setUiLang(s.sys.lang !== 0);
    syncClock();

    FieldBuddyEyes.setState(s.battery, s.charging, s.fcConnected, s.fcTarget || s.fcName, s.wifiMode, s.wifiConnected, s.sys, s.emote || 0, s.wxEffect || 0);

    if(!s.fcConnected) showDiagNoFc();

    // Header & Footer
    $('hdrFw').textContent = 'v' + s.fw;
    $('sbFw').textContent = 'v' + s.fw;
    $('sideIp').textContent = s.wifiIp || '-';
    $('sbWifi').textContent = (s.wifiMode === 1 ? 'AP ' : '') + (s.wifiIp || '-');

    const batTxt = (s.charging ? '⚡ ' : '') + s.battery + '%';
    const batCls = s.charging ? 'ok' : (s.battery <= 15 ? 'err' : '');
    $('hdrBat').textContent = batTxt;
    $('hdrBat').className = 'chip ' + batCls;
    $('sideBat').textContent = batTxt;
    $('mobBatPill').textContent = batTxt;
    $('mobBatPill').className = 'chip ' + batCls;
    $('sbBat').textContent = batTxt;

    const fcShort = s.fcConnected ? (s.fcTarget || s.fcName || 'FC OK') : 'Kein FC';
    $('hdrFc').innerHTML = '<span class="dot' + (s.fcConnected ? ' pulse' : '') + '"></span><span>' + esc(fcShort) + '</span>';
    $('hdrFc').className = 'chip ' + (s.fcConnected ? 'ok' : 'warn');
    $('sbFc').textContent = s.fcConnected ? (fcShort + (s.fcVer ? ' · ' + s.fcVer : '')) : 'Getrennt';

    const tempTxt = s.fcTempValid ? (s.fcTempC + ' °C') : '-- °C';
    const tempCls = !s.fcTempValid ? '' : (s.fcTempC >= 75 ? 'err' : (s.fcTempC >= 55 ? 'warn' : 'ok'));
    $('hdrTemp').textContent = 'FC ' + tempTxt;
    $('hdrTemp').className = 'chip hide-mob ' + tempCls;

    $('hdrOtg').textContent = '5V OTG: ' + (s.otgPower ? 'AN' : 'AUS');
    $('hdrOtg').className = 'chip btn-chip hide-mob ' + (s.otgPower ? 'warn' : '');

    // Dashboard KPIs
    $('kpiTemp').textContent = tempTxt;
    $('kpiTemp').className = 'kpi-val ' + (!s.fcTempValid ? 'c-mu' : (s.fcTempC >= 75 ? 'c-rd' : (s.fcTempC >= 55 ? 'c-am' : 'c-ok')));

    $('kpiVbat').textContent = s.vbatValid ? (s.vbat.toFixed(2) + ' V') : '-- V';
    $('kpiVbat').className = 'kpi-val ' + (s.vbatValid ? 'c-ok' : 'c-mu');
    $('kpiCells').textContent = (s.vbatValid && s.cells > 0) ? (s.cells + 'S LiPo erkannt') : 'Kein LiPo';

    $('kpiCpu').textContent = s.cpuValid ? (s.cpu + '%') : '--%';
    $('kpiCpu').className = 'kpi-val ' + (s.cpuValid ? 'c-cy' : 'c-mu');
    $('kpiVtx').textContent = 'VTX: ' + (s.vtxValid ? s.vtx : '--');

    $('kpiSats').textContent = s.gpsSats;
    $('kpiSats').className = 'kpi-val ' + (s.gpsFix >= 1 ? 'c-ok' : (s.gpsSats > 0 ? 'c-ice' : 'c-mu'));
    $('kpiGpsSub').textContent = s.gpsActive ? ('Aktiv · ' + fmtTime(s.gpsSec)) : (s.gpsMaxSat > 0 ? ('Max ' + s.gpsMaxSat + ' Sats') : 'Warm-Up pausiert');

    // Quick Actions
    const canBind = s.fcConnected && !s.bleConnected && !s.bblBusy;
    $('qaBind').disabled = !canBind;
    if(s.fcConnected && s.rxBindState === 2){
      $('qaBind').className = 'qa-btn on-gn';
      $('qaBindTop').textContent = 'ELRS / RX-LINK';
      $('qaBindTxt').textContent = 'ELRS gebunden!';
    }else if(s.fcConnected && s.rxBindState === 1){
      $('qaBind').className = 'qa-btn on-cy';
      $('qaBindTop').textContent = 'ELRS BIND · ' + s.rxBindSec + 's';
      $('qaBindTxt').textContent = 'Warte auf Funke...';
    }else{
      $('qaBind').className = 'qa-btn on-pu';
      $('qaBindTop').textContent = 'ELRS / CRSF / SPI';
      $('qaBindTxt').textContent = 'ELRS Bind starten';
    }
    if(s.rxBindState !== prevRxBindState){
      if(s.rxBindState === 2) showToast('ELRS erfolgreich gebunden! Funksignal aktiv', 'ok');
      else if(s.rxBindState === 3) showToast('ELRS Bind abgelaufen – kein RX-Signal erkannt', 'err');
      prevRxBindState = s.rxBindState;
    }
    $('qaOtg').className = 'qa-btn ' + (s.otgPower ? 'on-am' : '');
    $('qaOtgTxt').textContent = s.otgPower ? 'AN (5V aktiv)' : 'AUS';
    $('qaGps').className = 'qa-btn ' + (s.gpsActive ? (s.gpsFix >= 1 ? 'on-gn' : 'on-cy') : 'on-cy');
    $('qaGpsTxt').textContent = s.gpsActive ? (s.gpsSats + ' Sats · ' + fmtTime(s.gpsSec)) : 'Öffnen';

    // Dashboard Details
    $('fcStatus').textContent = s.fcConnected ? 'VERBUNDEN' : 'Warte auf USB-FC';
    $('fcStatus').className = 'v ' + (s.fcConnected ? 'c-ok' : 'c-am');
    $('fcTarget').textContent = s.fcConnected ? (s.fcTarget || s.fcName) : '-';
    $('fcMcu').textContent = s.fcConnected ? (s.fcMcu || s.fcVidPid) : '-';
    $('fcVer').textContent = (s.fcConnected && s.fcVer) ? s.fcVer : '-';
    const traf = fmtBytes(s.rxBytes) + ' / ' + fmtBytes(s.txBytes);
    $('rxtx').textContent = traf;
    $('sbTraffic').textContent = traf;

    $('blePill').innerHTML = '<span class="dot' + (s.bleConnected ? ' pulse' : '') + '"></span><span>' + (s.bleConnected ? 'BLE Aktiv' : 'BLE Bereit') + '</span>';
    $('blePill').className = 'chip ' + (s.bleConnected ? 'ok' : 'cy');
    $('bleState').textContent = s.bleConnected ? ('Verbunden (MTU ' + s.bleMtu + ')') : 'Advertising (FieldBuddy)';
    $('bleState').className = 'v ' + (s.bleConnected ? 'c-ok' : 'c-cy');
    $('sbBle').textContent = s.bleConnected ? ('Aktiv (MTU ' + s.bleMtu + ')') : 'Bereit';

    $('wifiInfo').textContent = (s.wifiMode === 1 ? 'Hotspot: ' : 'WLAN: ') + s.wifiSsid;
    $('batVal').textContent = s.battery + '%' + (s.charging ? ' (Lädt)' : '');
    $('otgState').textContent = s.otgPower ? 'AN (5V aktiv)' : 'AUS';
    $('otgState').className = 'v ' + (s.otgPower ? 'c-am' : 'c-mu');
    $('sdSummary').textContent = s.sdMounted ? ('FAT32 · ' + s.sdFreeMb + ' MB frei (' + s.bblCount + ' BBL)') : (s.sdError || 'Keine SD');
    $('sdSummary').className = 'v ' + (s.sdMounted ? 'c-ok' : 'c-am');

    // Sidebar & Mobile Badges
    $('nbGps').textContent = s.gpsActive ? (s.gpsSats + ' SAT') : 'AUS';
    $('nbGps').className = 'nav-badge ' + (s.gpsActive ? (s.gpsFix >= 1 ? 'on' : 'cy') : '');
    $('mdotGps').classList.toggle('show', !!s.gpsActive);

    $('nbBbl').textContent = s.bblBusy ? (s.bblPct + '%') : (s.flashSupported ? fmtBytes(s.flashUsed) : '--');
    $('nbBbl').className = 'nav-badge ' + (s.bblBusy ? 'am' : (s.flashUsed > 0 ? 'on' : ''));
    $('mdotBbl').classList.toggle('show', !!s.bblBusy);

    $('nbSd').textContent = s.sdMounted ? 'OK' : 'AUS';
    $('nbSd').className = 'nav-badge ' + (s.sdMounted ? 'on' : '');

    if($('nbWx')){
      $('nbWx').textContent = s.wxValid ? (Math.round(s.wxTemp) + '°C') : '--';
      $('nbWx').className = 'nav-badge ' + (s.wxValid ? (s.wxRating === 1 ? 'on' : (s.wxRating === 2 ? 'am' : '')) : '');
    }

    // GPS Tab
    let fixLabel = 'Pausiert', fixClass = '';
    if(!s.fcConnected){ fixLabel = 'Kein FC'; fixClass = 'warn'; }
    else if(s.gpsFix >= 1 && s.gpsSats >= 8){ fixLabel = '3D FIX BEREIT!'; fixClass = 'ok'; }
    else if(s.gpsFix >= 1){ fixLabel = '3D FIX'; fixClass = 'ok'; }
    else if(s.gpsSats > 0){ fixLabel = 'Sats gefunden!'; fixClass = 'cy'; }
    else if(s.gpsMaxSat > 0){ fixLabel = 'Sats verloren (Max ' + s.gpsMaxSat + ')'; fixClass = 'warn'; }
    else if(s.gpsActive){ fixLabel = 'Suche Sats...'; fixClass = 'warn'; }

    $('gpsFixBadge').textContent = fixLabel;
    $('gpsFixBadge').className = 'chip ' + fixClass;
    $('gpsFixTxt').textContent = fixLabel;
    $('gpsSatsBig').textContent = s.fcConnected ? s.gpsSats : 0;
    $('gpsMaxBig').textContent = s.fcConnected ? s.gpsMaxSat : 0;
    const gpsTarget = (s.sys && s.sys.gpsTarget >= 8) ? s.sys.gpsTarget : 12;
    const capped = Math.min(gpsTarget, s.fcConnected ? s.gpsSats : 0);
    $('gpsBar').style.width = Math.round((capped / gpsTarget) * 100) + '%';
    $('gpsPctLbl').textContent = capped + ' / ' + gpsTarget;
    $('gpsHdop').textContent = (s.fcConnected && s.gpsHdop > 0) ? (s.gpsHdop / 100).toFixed(2) : '--';
    $('gpsAlt').textContent = (s.fcConnected && s.gpsFix >= 1) ? (s.gpsAlt + ' m') : '--';
    $('gpsPkt').textContent = s.gpsPkt;
    $('gpsTime').textContent = fmtTime(s.gpsSec);
    $('gpsFcTemp').textContent = tempTxt;
    const gBtn = $('btnGpsToggle');
    gBtn.textContent = s.gpsActive ? 'Warm-Up beenden' : 'Warm-Up starten';
    gBtn.className = 'btn ' + (s.gpsActive ? 'rd' : 'gn');
    $('btnGpsOtg').textContent = s.otgPower ? '5V OTG: AN' : '5V OTG: AUS';
    $('btnGpsOtg').className = 'btn ' + (s.otgPower ? 'am' : '');

    // Blackbox Tab
    $('bblTempBadge').textContent = 'FC Temp: ' + tempTxt;
    $('bblTempBadge').className = 'chip ' + tempCls;
    if(s.fcConnected && s.flashSupported){
      $('flashInfo').textContent = fmtBytes(s.flashUsed) + ' / ' + fmtBytes(s.flashTotal);
    }else{
      $('flashInfo').textContent = s.fcConnected ? 'Kein Dataflash' : 'Kein FC';
    }
    const usedPct = (s.fcConnected && s.flashSupported && s.flashTotal > 0)
      ? Math.round((s.flashUsed / s.flashTotal) * 100) : 0;
    const barPct = s.bblBusy ? s.bblPct : (s.bblState === 3 ? 100 : usedPct);
    $('bblBar').style.width = barPct + '%';
    $('bblPctTxt').textContent = s.bblBusy ? (s.bblPct + '% · ' + s.bblKbps.toFixed(1) + ' KB/s') : (usedPct + '% belegt');
    $('bblMsg').textContent = s.bblBusy ? ('Übertrage: ' + s.bblMsg) : s.bblMsg;
    $('btnBblDl').style.display = s.bblBusy ? 'none' : '';
    $('btnBblDlErase').style.display = s.bblBusy ? 'none' : '';
    $('btnBblErase').style.display = s.bblBusy ? 'none' : '';
    $('btnBblCancel').style.display = s.bblBusy ? '' : 'none';
    $('btnBblDl').disabled = !(s.fcConnected && !s.bleConnected && s.sdMounted && s.flashSupported && s.flashUsed > 0);
    $('btnBblDlErase').disabled = $('btnBblDl').disabled;
    bblTransferBusy = !!s.bblBusy;
    $('btnBblErase').disabled = !(s.fcConnected && !s.bleConnected && s.flashSupported && s.flashTotal > 0);

    // SD Badge
    $('sdBadge').textContent = s.sdMounted ? ('FAT32 · ' + s.sdFreeMb + ' MB frei') : 'Nicht gemountet';
    $('sdBadge').className = 'chip ' + (s.sdMounted ? 'ok' : 'warn');

    // Device Load / Resource Monitor (System Tab)
    if(s.dev && $('devCpuVal')){
      const d = s.dev;
      const fmtUp = (sec) => {
        const h = Math.floor(sec / 3600), m = Math.floor((sec % 3600) / 60), sc = sec % 60;
        return String(h).padStart(2,'0') + ':' + String(m).padStart(2,'0') + ':' + String(sc).padStart(2,'0');
      };
      const loadBarCls = (p) => (p >= 85 ? 'rd' : (p >= 65 ? 'am' : 'cy'));
      const loadTxtCls = (p) => (p >= 85 ? 'c-rd' : (p >= 65 ? 'c-am' : 'c-cy'));

      $('devBadge').textContent = d.mhz + ' MHz · Uptime ' + fmtUp(d.uptime || 0);

      const cpuP = Math.max(0, Math.min(100, d.cpu || 0));
      $('devCpuVal').textContent = cpuP + '%';
      $('devCpuVal').className = 'dev-stat-val ' + loadTxtCls(cpuP);
      $('devCpuBar').style.width = cpuP + '%';
      $('devCpuBar').className = 'pbar-fill ' + loadBarCls(cpuP);
      $('devCpuSub').textContent = d.mhz + ' MHz · Max-Loop ' + (d.maxLoop || 0) + ' ms · ' + (d.loopHz || 0) + ' Hz';

      const hTot = d.heapTot || 1, hUsed = Math.max(0, hTot - (d.heapFree || 0));
      const ramP = Math.min(100, Math.round((hUsed / hTot) * 100));
      $('devRamVal').textContent = ramP + '%';
      $('devRamVal').className = 'dev-stat-val ' + loadTxtCls(ramP);
      $('devRamBar').style.width = ramP + '%';
      $('devRamBar').className = 'pbar-fill ' + loadBarCls(ramP);
      $('devRamSub').textContent = Math.round(hUsed / 1024) + ' / ' + Math.round(hTot / 1024) + ' KB belegt · Min frei: ' + Math.round((d.heapMin || 0) / 1024) + ' KB (Blk ' + Math.round((d.heapBlk || 0) / 1024) + ' KB)';

      if(d.psramTot > 0){
        const pUsed = Math.max(0, d.psramTot - (d.psramFree || 0));
        const pPct = Math.min(100, Math.round((pUsed / d.psramTot) * 100));
        $('devPsramVal').textContent = pPct + '%';
        $('devPsramBar').style.width = pPct + '%';
        $('devPsramSub').textContent = (pUsed / 1048576).toFixed(2) + ' / ' + (d.psramTot / 1048576).toFixed(1) + ' MB belegt';
      } else {
        $('devPsramVal').textContent = '--';
        $('devPsramBar').style.width = '0%';
        $('devPsramSub').textContent = 'Kein PSRAM aktiv';
      }

      const fTot = d.flashTot || 1, fUsed = d.flashUsed || 0;
      const fPct = Math.min(100, Math.round((fUsed / fTot) * 100));
      $('devFlashVal').textContent = fPct + '%';
      $('devFlashBar').style.width = fPct + '%';
      $('devFlashSub').textContent = (fUsed / 1048576).toFixed(2) + ' / ' + (fTot / 1048576).toFixed(2) + ' MB belegt (OTA-Slot)';

      const ct = Number(d.chipTemp || 0);
      $('devTempVal').textContent = ct.toFixed(1) + ' °C';
      $('devTempVal').className = 'v ' + (ct >= 72 ? 'c-rd' : (ct >= 58 ? 'c-am' : 'c-ok'));

      $('devVbatVal').textContent = d.vbatMv > 0 ? ((d.vbatMv / 1000).toFixed(2) + ' V (' + s.battery + '%)') : (s.battery + '%');
      $('devVbatVal').className = 'v ' + (s.charging ? 'c-ok' : (s.battery <= 15 ? 'c-rd' : 'c-ice'));

      if(s.otgPower){
        $('devVbusVal').textContent = '5V OTG aktiv';
        $('devVbusVal').className = 'v c-am';
      } else if(d.vbusMv > 4300){
        $('devVbusVal').textContent = (d.vbusMv / 1000).toFixed(2) + ' V (USB-In)';
        $('devVbusVal').className = 'v c-ok';
      } else {
        $('devVbusVal').textContent = 'Kein USB-In';
        $('devVbusVal').className = 'v c-mu';
      }

      if(s.wifiMode === 2 && d.rssi !== 0){
        $('devRssiVal').textContent = d.rssi + ' dBm';
        $('devRssiVal').className = 'v ' + (d.rssi >= -62 ? 'c-ok' : (d.rssi >= -75 ? 'c-am' : 'c-rd'));
      } else if(s.wifiMode === 1){
        $('devRssiVal').textContent = 'AP · ' + (d.apClients || 0) + ' Client' + ((d.apClients || 0) === 1 ? '' : 's');
        $('devRssiVal').className = 'v c-pu';
      } else {
        $('devRssiVal').textContent = '--';
        $('devRssiVal').className = 'v c-mu';
      }
    }

    // Sync Settings without clobbering open dropdowns
    ['showFcTemp','showVbat','showCpuLoad','showVtxInfo','showTraffic'].forEach(k => {
      const row = $('sw-' + k);
      if(row) row.classList.toggle('on', !!s.telem[k]);
    });
    setSelectSafe('selLang', s.sys.lang);
    setSelectSafe('selIdle', s.sys.idle);
    setSelectSafe('selEyeStyle', s.sys.eyeStyle || 0);
    setSelectSafe('selEyeColor', s.sys.eyeColor || 0);
    setSelectSafe('selEyeSpeed', (typeof s.sys.eyeSpeed === 'number') ? s.sys.eyeSpeed : 1);
    setSelectSafe('selEmoteDur', (typeof s.sys.emoteDur === 'number') ? s.sys.emoteDur : 6);
    syncDurButtons((typeof s.sys.emoteDur === 'number') ? s.sys.emoteDur : 6);
    setSelectSafe('selIdleBat', s.sys.idleBat || 0);
    setSelectSafe('selSleep', s.sys.sleep);
    setSelectSafe('selBright', s.sys.bright);
    setSelectSafe('selFlip', s.sys.flip ? 1 : 0);
    setSelectSafe('selGpsTarget', s.sys.gpsTarget || 12);
    setSelectSafe('selSdLog', s.sys.sdLog ? 1 : 0);
    ['showWifi','weatherEyes','batMood','bootAnim','otgAutoOff','pauseWifiOnBle','soundSig','soundBud','soundTch'].forEach(k => {
      const row = $('sw-' + k);
      if(row) row.classList.toggle('on', !!s.sys[k]);
    });
    const sv = (typeof s.sys.soundVol === 'number') ? s.sys.soundVol : 2;
    if($('hidSoundVol')) $('hidSoundVol').value = String(sv);
    const vNames = ['AUS', 'LEISE', 'MITTEL', 'LAUT'];
    if($('nbAudio')){
      $('nbAudio').textContent = vNames[sv] || 'MITTEL';
      $('nbAudio').className = 'nav-badge ' + (sv > 0 ? 'on' : '');
    }
    if($('audVolBadge')){
      $('audVolBadge').textContent = sv === 0 ? 'Stumm (AUS)' : ('Lautstärke: ' + (vNames[sv] || 'MITTEL'));
      $('audVolBadge').className = 'chip ' + (sv > 0 ? 'ok' : 'warn');
    }
    document.querySelectorAll('#audVolBtns .prof-btn').forEach(b => {
      b.classList.toggle('active', Number(b.dataset.vol) === sv);
    });
    if(!ssidInit && s.savedSsid){
      $('staSsid').value = s.savedSsid;
      ssidInit = true;
    }
    if(s.apSsid && document.activeElement !== $('apSsid') && !$('apSsid').value){
      $('apSsid').value = s.apSsid;
    }
    if(activeTab === 'gps') refreshGpsSats();
    if(activeTab === 'weather') refreshWeather();
  }catch(e){}
}

let wxLocInit = false;
function wmoMeta(code, isDay){
  if(code === 0) return { ico: isDay ? '☀️' : '🌙', txt: 'Klar' };
  if(code === 1) return { ico: isDay ? '🌤️' : '🌙', txt: 'Überwiegend klar' };
  if(code === 2) return { ico: '⛅', txt: 'Teilweise bewölkt' };
  if(code === 3) return { ico: '☁️', txt: 'Bedeckt' };
  if(code === 45 || code === 48) return { ico: '🌫️', txt: 'Nebel' };
  if(code >= 51 && code <= 57) return { ico: '🌦️', txt: 'Nieselregen' };
  if((code >= 61 && code <= 67) || (code >= 80 && code <= 82)) return { ico: '🌧️', txt: 'Regen' };
  if((code >= 71 && code <= 77) || code === 85 || code === 86) return { ico: '❄️', txt: 'Schnee' };
  if(code >= 95) return { ico: '⛈️', txt: 'Gewitter' };
  return { ico: '☁️', txt: 'Wetter' };
}

async function refreshWeather(){
  try{
    const r = await fetch('/api/weather');
    const w = await r.json();
    if(!wxLocInit && w.hasLoc){
      if(document.activeElement !== $('wxName')) $('wxName').value = w.locName || '';
      if(document.activeElement !== $('wxLat')) $('wxLat').value = Number(w.lat).toFixed(4);
      if(document.activeElement !== $('wxLon')) $('wxLon').value = Number(w.lon).toFixed(4);
      wxLocInit = true;
    }
    $('wxNetHint').textContent = w.hasInternet ? 'WLAN-Internet aktiv' : 'Offline (Cache)';
    $('btnWxRefresh').disabled = !w.hasInternet || !w.hasLoc || w.fetching;
    $('btnWxRefresh').textContent = w.fetching ? 'Lade Wetter...' : 'Jetzt aktualisieren';

    if(!w.hasLoc){
      $('wxRateBadge').textContent = 'Kein Ort';
      $('wxRateBadge').className = 'chip warn';
      $('wxLocTitle').textContent = 'Kein Standort gesetzt';
      $('wxTempBig').textContent = '-- °C';
      $('wxCondTxt').textContent = 'Suche unten deinen Ort oder übernimm das Quad-GPS';
      return;
    }
    $('wxLocTitle').textContent = w.locName + ' (' + Number(w.lat).toFixed(3) + ', ' + Number(w.lon).toFixed(3) + ')';

    if(!w.valid){
      $('wxRateBadge').textContent = w.fetching ? 'Lädt...' : (w.hasInternet ? 'Warte...' : 'Offline');
      $('wxRateBadge').className = 'chip warn';
      $('wxTempBig').textContent = '-- °C';
      $('wxCondTxt').textContent = w.hasError ? w.err : (w.hasInternet ? 'Klicke auf Aktualisieren' : 'WLAN-Station mit Internet nötig');
      return;
    }

    const m = wmoMeta(w.wmo, w.isDay);
    $('wxIcon').textContent = m.ico;
    $('wxTempBig').textContent = Number(w.tempC).toFixed(1) + ' °C';
    $('wxCondTxt').textContent = m.txt;

    const rMap = { 1:['FLUG OK','ok'], 2:['WINDIG / ACHTUNG','warn'], 3:['FLUGWARNUNG','err'] };
    const rm = rMap[w.rating] || ['--',''];
    $('wxRateBadge').textContent = rm[0];
    $('wxRateBadge').className = 'chip ' + rm[1];

    const mins = Math.floor((w.ageSec || 0) / 60);
    $('wxAgeTxt').textContent = mins <= 0 ? 'Gerade aktualisiert' : ('Vor ' + mins + ' Min. aktualisiert');

    $('wxWind').textContent = Math.round(w.wind) + ' km/h';
    $('wxWind').className = 'kpi-val ' + (w.wind >= 28 ? 'c-rd' : (w.wind >= 18 ? 'c-am' : 'c-ok'));
    $('wxDir').textContent = 'Richtung: ' + (w.compass || '--') + ' (' + w.dir + '°)';

    $('wxGust').textContent = Math.round(w.gust) + ' km/h';
    $('wxGust').className = 'kpi-val ' + (w.gust >= 38 ? 'c-rd' : (w.gust >= 26 ? 'c-am' : 'c-cy'));

    $('wxRain').textContent = w.rainProb + '%';
    $('wxRain').className = 'kpi-val ' + (w.rainProb >= 55 || w.precip > 0.1 ? 'c-rd' : (w.rainProb >= 30 ? 'c-am' : 'c-ok'));
    $('wxPrecip').textContent = Number(w.precip).toFixed(1) + ' mm/h';

    $('wxHum').textContent = w.hum + '%';
    $('wxHum').className = 'kpi-val c-ice';

    if(Array.isArray(w.hourly) && w.hourly.length){
      $('wxHourly').innerHTML = w.hourly.map(h => {
        const hm = wmoMeta(h.wmo, true);
        return '<div class="wx-slot"><div class="wx-slot-t">' + esc(h.t) + '</div>' +
          '<div class="wx-slot-i">' + hm.ico + '</div>' +
          '<div class="wx-slot-v">' + Math.round(h.temp) + '°C</div>' +
          '<div class="wx-slot-m">💧 ' + h.rain + '% · 💨 ' + Math.round(h.wind) + ' km/h</div></div>';
      }).join('');
    }
  }catch(e){}
}

async function searchWeatherLoc(){
  const q = $('wxSearchQ').value.trim();
  if(q.length < 2){ showToast('Bitte mindestens 2 Zeichen eingeben', 'err'); return; }
  $('wxSearchStatus').textContent = 'Suche Ort über Open-Meteo...';
  $('wxSearchResults').innerHTML = '';
  try{
    const r = await fetch('/api/weather/search?q=' + encodeURIComponent(q));
    const d = await r.json();
    if(d.error === 'no_internet'){
      $('wxSearchStatus').textContent = 'Ortssuche braucht WLAN-Internet (im Hotspot-Modus bitte Koordinaten manuell eingeben oder Quad-GPS nutzen).';
      return;
    }
    const list = Array.isArray(d.results) ? d.results : [];
    if(!list.length){ $('wxSearchStatus').textContent = 'Kein passender Ort gefunden.'; return; }
    $('wxSearchStatus').textContent = list.length + ' Treffer (antippen zum Übernehmen):';
    $('wxSearchResults').innerHTML = list.map((it, idx) => {
      const sub = [it.admin, it.country].filter(Boolean).join(', ');
      return '<div class="net-row" data-widx="' + idx + '"><span>' + esc(it.name) +
        (sub ? (' <small style="color:var(--mu)">(' + esc(sub) + ')</small>') : '') +
        '</span><span class="c-cy">' + Number(it.lat).toFixed(2) + ', ' + Number(it.lon).toFixed(2) + '</span></div>';
    }).join('');
    $('wxSearchResults').querySelectorAll('.net-row').forEach(el => {
      el.onclick = () => {
        const it = list[Number(el.dataset.widx)];
        $('wxName').value = it.name;
        $('wxLat').value = Number(it.lat).toFixed(4);
        $('wxLon').value = Number(it.lon).toFixed(4);
        saveWeatherLoc();
      };
    });
  }catch(e){ $('wxSearchStatus').textContent = 'Suche fehlgeschlagen.'; }
}

async function saveWeatherLoc(){
  const name = $('wxName').value.trim();
  const lat = $('wxLat').value.trim();
  const lon = $('wxLon').value.trim();
  if(!lat || !lon){ showToast('Bitte Breiten- und Längengrad angeben', 'err'); return; }
  const p = new URLSearchParams({name, lat, lon});
  const r = await fetch('/api/weather/location', {method:'POST', body:p});
  const txt = await r.text();
  showToast(txt, r.ok ? 'ok' : 'err');
  if(r.ok){
    wxLocInit = true;
    $('wxSearchResults').innerHTML = '';
    $('wxSearchStatus').textContent = '';
    setTimeout(refreshWeather, 900);
  }
}

async function useQuadGpsLoc(){
  const r = await fetch('/api/weather/from_gps', {method:'POST'});
  const txt = await r.text();
  showToast(txt, r.ok ? 'ok' : 'err');
  if(r.ok){ wxLocInit = false; setTimeout(refreshWeather, 900); }
}

function useBrowserLoc(){
  if(!navigator.geolocation){
    showToast('Browser unterstützt keine Standortabfrage', 'err');
    return;
  }
  showToast('Frage Browser-Standort ab...');
  navigator.geolocation.getCurrentPosition(pos => {
    $('wxName').value = $('wxName').value.trim() || T('Mein Standort');
    $('wxLat').value = pos.coords.latitude.toFixed(5);
    $('wxLon').value = pos.coords.longitude.toFixed(5);
    saveWeatherLoc();
  }, () => {
    showToast('Browser blockiert GPS über HTTP – bitte Ort suchen, manuell eingeben oder Quad-GPS nutzen', 'err');
  }, {timeout:8000});
}

async function refreshWeatherNow(){
  const r = await fetch('/api/weather/refresh', {method:'POST'});
  const txt = await r.text();
  showToast(txt, r.ok ? 'ok' : 'err');
  if(r.ok) setTimeout(refreshWeather, 1400);
}

/* ================= QUAD-DIAGNOSE (FEATURES 1-6) ================= */
let diagTimer = null;
let diagInFlight = false;
const gyroHist = [];

const ARM_FLAGS = [
  [0,  'NO_GYRO',      'Kein Gyro erkannt',      'rd'],
  [1,  'FAILSAFE',     'Failsafe aktiv',         'rd'],
  [2,  'RXLOSS',       'Kein RC-Empfang',        'am'],
  [3,  'BAD_RX_REC',   'RX-Recovery',            'am'],
  [4,  'BOXFAILSAFE',  'Failsafe-Schalter',      'am'],
  [5,  'RUNAWAY',      'Runaway Takeoff',        'rd'],
  [6,  'CRASH',        'Crash erkannt',          'rd'],
  [7,  'THROTTLE',     'Gas nicht auf 0',        'am'],
  [8,  'ANGLE',        'Quad steht zu schräg',   'am'],
  [9,  'BOOTGRACE',    'FC bootet noch',         'cy'],
  [10, 'NOPREARM',     'Pre-Arm fehlt',          'am'],
  [11, 'LOAD',         'CPU-Last zu hoch',       'rd'],
  [12, 'CALIBRATING',  'Kalibrierung läuft',     'cy'],
  [13, 'CLI',          'CLI aktiv',              'cy'],
  [14, 'CMS',          'OSD-Menü offen',         'cy'],
  [15, 'BST',          'BST aktiv',              'cy'],
  [16, 'MSP',          'USB/MSP aktiv (normal)', 'cy'],
  [17, 'PARALYZE',     'Paralyze aktiv',         'rd'],
  [18, 'GPS',          'Warte auf GPS-Fix',      'am'],
  [19, 'RESC',         'GPS-Rescue aktiv',       'am'],
  [20, 'RPMFILTER',    'RPM-Filter / DShot',     'rd'],
  [21, 'REBOOT_REQ',   'FC-Neustart nötig',      'am'],
  [22, 'DSHOT_BB',     'DShot Bitbang',          'rd'],
  [23, 'NO_ACC_CAL',   'Acc nicht kalibriert',   'am'],
  [24, 'MOTOR_PROTO',  'Kein Motor-Protokoll',   'rd'],
  [25, 'ARM_SWITCH',   'Arm-Schalter schon AN',  'am']
];

const BOX_NAMES = {
  0:'ARM', 1:'ANGLE', 2:'HORIZON', 13:'BEEPER', 19:'OSD OFF', 26:'BLACKBOX',
  27:'FAILSAFE', 28:'AIRMODE', 30:'FPV ANGLE MIX', 35:'TURTLE MODE',
  36:'PREARM', 39:'VTX PIT MODE', 46:'GPS RESCUE', 47:'ACRO TRAINER',
  49:'LAUNCH CTRL', 53:'CRASH RECOVERY'
};

const MOTOR_PROTOS = ['PWM','OneShot125','OneShot42','MultiShot','Brushed','DShot150','DShot300','DShot600','ProShot1000','Disabled'];
const RX_PROTOS = ['SPEK1024','SPEK2048','SBUS','SUMD','SUMH','XB_B','XB_RJ01','IBUS','JETI','CRSF / ELRS','SRXL','CUSTOM','FPORT','SRXL2','GHST'];

function portName(id){
  if(id === 20) return 'USB VCP';
  if(id >= 0 && id < 10) return 'UART ' + (id + 1);
  if(id >= 30 && id <= 35) return 'SOFTSERIAL ' + (id - 29);
  if(id === 40) return 'LPUART 1';
  if(id >= 50 && id <= 65) return 'UART ' + (id - 50); // newer Betaflight numbering
  if(id >= 70 && id <= 79) return 'PIOUART ' + (id - 70);
  return 'PORT ' + id;
}

function decodePortFuncs(m){
  const list = [];
  if(m & (1<<0))  list.push(['MSP','cy']);
  if(m & (1<<1))  list.push(['GPS','ok']);
  if(m & (1<<2))  list.push(['Telem FrSky','pu']);
  if(m & (1<<3))  list.push(['Telem HoTT','pu']);
  if(m & (1<<4))  list.push(['Telem LTM','pu']);
  if(m & (1<<5))  list.push(['SmartPort','pu']);
  if(m & (1<<6))  list.push(['Serial RX','ok']);
  if(m & (1<<7))  list.push(['Blackbox','am']);
  if(m & (1<<9))  list.push(['MAVLink','pu']);
  if(m & (1<<10)) list.push(['ESC Telem','am']);
  if(m & (1<<11)) list.push(['SmartAudio VTX','pu']);
  if(m & (1<<12)) list.push(['Telem iBus','pu']);
  if(m & (1<<13)) list.push(['Tramp VTX','pu']);
  if(m & (1<<14)) list.push(['RunCam/Cam','cy']);
  if(m & (1<<15)) list.push(['LiDAR','cy']);
  if(m & (1<<17)) list.push(['MSP DisplayPort','pu']);
  return list;
}

function drawHorizon(rollDeg, pitchDeg, valid){
  const cv = $('diagHoriz');
  if(!cv) return;
  const ctx = cv.getContext('2d');
  const w = cv.width, h = cv.height, cx = w/2, cy = h/2;
  ctx.clearRect(0, 0, w, h);
  ctx.fillStyle = '#05080D';
  ctx.fillRect(0, 0, w, h);
  if(!valid){
    ctx.fillStyle = '#64748B'; ctx.font = '700 12px system-ui'; ctx.textAlign = 'center';
    ctx.fillText(T('Warte auf IMU...'), cx, cy + 4);
    return;
  }
  ctx.save();
  ctx.translate(cx, cy);
  ctx.rotate((-rollDeg * Math.PI) / 180);
  const py = Math.max(-45, Math.min(45, pitchDeg * 1.1));
  ctx.fillStyle = '#0C2D48'; ctx.fillRect(-140, -140, 280, 140 + py);
  ctx.fillStyle = '#291D12'; ctx.fillRect(-140, py, 280, 140);
  ctx.strokeStyle = '#38BDF8'; ctx.lineWidth = 2;
  ctx.beginPath(); ctx.moveTo(-140, py); ctx.lineTo(140, py); ctx.stroke();
  ctx.strokeStyle = 'rgba(248,250,252,.45)'; ctx.lineWidth = 1;
  [-22, 22].forEach(dy => {
    ctx.beginPath(); ctx.moveTo(-24, py + dy); ctx.lineTo(24, py + dy); ctx.stroke();
  });
  ctx.restore();
  // Fixed center quad marker
  ctx.strokeStyle = '#FACC15'; ctx.lineWidth = 2.4;
  ctx.beginPath();
  ctx.moveTo(cx - 26, cy); ctx.lineTo(cx - 8, cy);
  ctx.moveTo(cx + 8, cy);  ctx.lineTo(cx + 26, cy);
  ctx.moveTo(cx, cy - 6);  ctx.lineTo(cx, cy + 6);
  ctx.stroke();
}

// Clear all live values so nothing from an unplugged / paused FC stays on screen
function resetDiagView(hint){
  const set = (id, txt, cls) => { $(id).textContent = txt; if(cls) $(id).className = cls; };
  set('dgSens', '--', 'kpi-val c-mu');   set('dgSensSub', 'Gyro / Acc / Baro / GPS');
  set('dgBat', '-- V', 'kpi-val c-mu');  set('dgBatSub', '-- A · -- mAh');
  set('dgVtx', '--', 'kpi-val c-mu');    set('dgVtxSub', 'Band / Power / Pit');
  set('dgFlash', '--%', 'kpi-val c-mu'); set('dgFlashSub', 'Speicherbelegung');
  set('dgRssiTxt', 'RSSI: --');
  set('dgAttRP', '--° / --°'); set('dgAttY', '--°');
  set('dgGyroXYZ', '--'); set('dgGyroSpread', '--'); set('dgGyroBadge', '--', 'chip');
  set('dgLoopMeta', '--');
  $('dgModePills').innerHTML = '<span class="dg-pill">' + hint + '</span>';
  $('dgRcList').innerHTML = '<div class="c-mu" style="font-size:.82rem">' + hint + '</div>';
  $('dgSetupPills').innerHTML = '<span class="dg-pill">' + hint + '</span>';
  $('dgUartBody').innerHTML = '<tr><td colspan="2" class="sat-empty">' + hint + '</td></tr>';
  document.querySelectorAll('.prof-btn').forEach(b => { b.classList.remove('active'); b.disabled = true; });
  $('btnCalAcc').disabled = true;
  gyroHist.length = 0;
  drawHorizon(0, 0, false);
}

function showDiagNoFc(){
  resetDiagView('Kein FC verbunden');
  $('dgAmpelBadge').textContent = 'Kein FC'; $('dgAmpelBadge').className = 'chip warn';
  $('nbDiag').textContent = '--'; $('nbDiag').className = 'nav-badge';
  $('dgFcMeta').textContent = 'Kein Flight Controller per USB-C verbunden';
  $('dgBlockerPills').innerHTML = '<span class="dg-pill am">Quad per USB-C anstecken (ohne LiPo ggf. 5V OTG einschalten)</span>';
}

function startDiagLoop(){
  stopDiagLoop();
  refreshDiag();
  diagTimer = setInterval(refreshDiag, 360);
}
function stopDiagLoop(){
  if(diagTimer){ clearInterval(diagTimer); diagTimer = null; }
}

async function refreshDiag(){
  if(diagInFlight || activeTab !== 'diag') return;
  diagInFlight = true;
  try{
    // Time limit: a hanging request must not block all following updates (diagInFlight)
    const ac = new AbortController();
    const to = setTimeout(() => ac.abort(), 4000);
    let d;
    try{
      d = await (await fetch('/api/diag', {signal: ac.signal})).json();
    }finally{ clearTimeout(to); }

    const nb = $('nbDiag');
    const badge = $('dgAmpelBadge');
    const canAct = d.fc && !d.bleBusy && !d.bblBusy;
    if($('btnCalAcc')) $('btnCalAcc').disabled = !canAct;
    document.querySelectorAll('.prof-btn').forEach(b => b.disabled = !canAct);

    if(!d.fc){
      showDiagNoFc();
      return;
    }
    if(d.bleBusy || d.bblBusy){
      badge.textContent = d.bleBusy ? 'BLE aktiv' : 'Blackbox aktiv'; badge.className = 'chip cy';
      if(nb){ nb.textContent = 'PAUSE'; nb.className = 'nav-badge'; }
      $('dgFcMeta').textContent = 'FC verbunden – Diagnose pausiert';
      $('dgBlockerPills').innerHTML = '<span class="dg-pill am">' + (d.bleBusy
        ? 'Betaflight-App ist per Bluetooth verbunden. Dort trennen, dann startet die Diagnose automatisch.'
        : 'Blackbox-Vorgang läuft. Die Diagnose startet danach automatisch.') + '</span>';
      resetDiagView('Diagnose pausiert');
      return;
    }

    $('dgFcMeta').textContent = [d.fcTarget, d.fcVer, d.fcMcu].filter(Boolean).join(' · ') || 'FC verbunden';

    // 1. Arming blockers & Pre-Flight Ampel
    const activeFlags = [];
    let hardBlock = 0, softBlock = 0;
    if(d.statusValid){
      ARM_FLAGS.forEach(([bit, name, desc, cls]) => {
        if((d.armFlags & (1 << bit)) !== 0){
          activeFlags.push({ name, desc, cls, isMsp: (bit === 16) });
          if(bit !== 16 && bit !== 9 && bit !== 12){
            if(cls === 'rd') hardBlock++; else softBlock++;
          }
        }
      });
    }

    const vtxPitWarn = d.vtxValid && d.vtxPit;
    const flashPct = (d.flashSup && d.flashTotal > 0) ? Math.round((d.flashUsed / d.flashTotal) * 100) : 0;
    const flashFull = d.flashSup && flashPct >= 90;
    const perCell = (d.vbatValid && d.cells > 0 && d.vbat > 1.0) ? (d.vbat / d.cells) : 0;
    const lowLiPo = (perCell > 0.5 && perCell < 3.68);

    if(!d.statusValid){
      badge.textContent = 'Lese FC...'; badge.className = 'chip';
    } else if(hardBlock > 0 || vtxPitWarn || lowLiPo){
      badge.textContent = hardBlock > 0 ? 'ARMING BLOCKIERT' : 'ACHTUNG PRÜFEN';
      badge.className = 'chip ' + (hardBlock > 0 ? 'err' : 'warn');
      if(nb){ nb.textContent = '!'; nb.className = 'nav-badge am'; }
    } else if(softBlock > 0 || flashFull){
      badge.textContent = 'HINWEISE'; badge.className = 'chip warn';
      if(nb){ nb.textContent = '!'; nb.className = 'nav-badge am'; }
    } else {
      badge.textContent = 'PRE-FLIGHT OK'; badge.className = 'chip ok';
      if(nb){ nb.textContent = 'OK'; nb.className = 'nav-badge on'; }
    }

    if(!d.statusValid){
      $('dgBlockerPills').innerHTML = '<span class="dg-pill">Lese Arming-Flags...</span>';
    } else if(activeFlags.length === 0){
      $('dgBlockerPills').innerHTML = '<span class="dg-pill ok">✓ Keine Arming-Blocker aktiv</span>';
    } else {
      $('dgBlockerPills').innerHTML = activeFlags.map(f =>
        '<span class="dg-pill ' + f.cls + '" title="' + esc(f.desc) + '">' + esc(f.name) + ' &middot; ' + esc(f.desc) + '</span>'
      ).join('');
    }

    // Sensor check
    const sm = d.sensors || 0;
    const sensArr = [
      ['GYRO', (sm & 32) !== 0],
      ['ACC',  (sm & 1)  !== 0],
      ['BARO', (sm & 2)  !== 0],
      ['MAG',  (sm & 4)  !== 0],
      ['GPS',  (sm & 8)  !== 0]
    ];
    const okSens = sensArr.filter(x => x[1]).map(x => x[0]);
    $('dgSens').textContent = okSens.length ? okSens.join(' · ') : 'Keine';
    $('dgSens').className = 'kpi-val ' + ((sm & 32) ? 'c-ok' : 'c-rd');
    $('dgSensSub').textContent = 'I2C Err: ' + d.i2cErr + ' · CPU: ' + d.cpu + '%';

    // Battery & Idle Current
    if(d.vbatValid && d.vbat > 0.5){
      $('dgBat').textContent = d.vbat.toFixed(2) + ' V' + (d.cells > 0 ? (' (' + d.cells + 'S)') : '');
      $('dgBat').className = 'kpi-val ' + (lowLiPo ? 'c-rd' : (perCell >= 3.85 ? 'c-ok' : 'c-am'));
      $('dgBatSub').textContent = (perCell > 0 ? (perCell.toFixed(2) + ' V/Z · ') : '') + d.amps.toFixed(2) + ' A · ' + d.mah + ' mAh';
    } else {
      $('dgBat').textContent = 'Nur USB';
      $('dgBat').className = 'kpi-val c-mu';
      $('dgBatSub').textContent = 'Kein Flugakku angesteckt';
    }

    // VTX
    $('dgVtx').textContent = d.vtxValid ? d.vtx : '--';
    $('dgVtx').className = 'kpi-val ' + (vtxPitWarn ? 'c-rd' : (d.vtxValid ? 'c-pu' : 'c-mu'));
    $('dgVtxSub').textContent = vtxPitWarn ? 'ACHTUNG: VTX im PIT-MODE!' : (d.vtxValid ? 'VTX aktiv' : 'Kein SmartAudio/Tramp');

    // Flash
    if(d.flashSup && d.flashTotal > 0){
      $('dgFlash').textContent = flashPct + '%';
      $('dgFlash').className = 'kpi-val ' + (flashFull ? 'c-am' : 'c-ok');
      $('dgFlashSub').textContent = fmtBytes(d.flashUsed) + ' / ' + fmtBytes(d.flashTotal);
    } else {
      $('dgFlash').textContent = 'N/A';
      $('dgFlash').className = 'kpi-val c-mu';
      $('dgFlashSub').textContent = 'Kein Dataflash';
    }

    // 2. Live RC & Modes
    $('dgRssiTxt').textContent = 'RSSI: ' + (d.rssi > 0 ? (Math.round((d.rssi / 1023) * 100) + '%') : '--');
    const modes = Array.isArray(d.activeModes) ? d.activeModes : [];
    if(modes.length){
      $('dgModePills').innerHTML = modes.map(id => {
        const lbl = BOX_NAMES[id] || ('MODE #' + id);
        const cls = (id === 0 || id === 36) ? 'ok' : ((id === 27 || id === 39) ? 'rd' : 'cy');
        return '<span class="dg-pill ' + cls + '">' + esc(lbl) + '</span>';
      }).join('');
    } else {
      $('dgModePills').innerHTML = '<span class="dg-pill">Keine aktiven Modi (Schalter umlegen zum Testen)</span>';
    }

    const rc = Array.isArray(d.rc) ? d.rc : [];
    if(d.rcValid && rc.length >= 4){
      const names = ['Roll','Pitch','Yaw','Throttle','AUX 1','AUX 2','AUX 3','AUX 4','AUX 5','AUX 6','AUX 7','AUX 8'];
      $('dgRcList').innerHTML = rc.map((val, idx) => {
        const pct = Math.max(0, Math.min(100, ((val - 1000) / 1000) * 100));
        return '<div class="rc-row"><span class="rc-lbl">' + (names[idx] || ('CH ' + (idx+1))) + '</span>' +
          '<div class="rc-track"><div class="rc-mid"></div><div class="rc-fill' + (idx >= 4 ? ' aux' : '') + '" style="width:' + pct.toFixed(1) + '%"></div></div>' +
          '<span class="rc-val">' + val + '</span></div>';
      }).join('');
    } else {
      $('dgRcList').innerHTML = '<div class="c-mu" style="font-size:.82rem">Keine RC-Daten – Funke einschalten &amp; Empfänger prüfen.</div>';
    }

    // 3. Crash-Check: Attitude & Gyro rest noise
    drawHorizon(d.roll || 0, d.pitch || 0, !!d.attValid);
    $('dgAttRP').textContent = d.attValid ? (d.roll.toFixed(1) + '° / ' + d.pitch.toFixed(1) + '°') : '--° / --°';
    $('dgAttY').textContent = d.attValid ? (d.yaw + '°') : '--°';
    if(d.imuValid && Array.isArray(d.gyro) && d.gyro.length === 3){
      $('dgGyroXYZ').textContent = d.gyro[0] + ' / ' + d.gyro[1] + ' / ' + d.gyro[2];
      gyroHist.push(d.gyro.slice());
      if(gyroHist.length > 14) gyroHist.shift();
      let maxSpread = 0;
      for(let ax = 0; ax < 3; ax++){
        let mn = 99999, mx = -99999;
        gyroHist.forEach(s => { if(s[ax] < mn) mn = s[ax]; if(s[ax] > mx) mx = s[ax]; });
        if(mx - mn > maxSpread) maxSpread = mx - mn;
      }
      $('dgGyroSpread').textContent = '±' + Math.round(maxSpread / 2);
      const gb = $('dgGyroBadge');
      if(maxSpread <= 24){ gb.textContent = 'Gyro ruhig (OK)'; gb.className = 'chip ok'; }
      else if(maxSpread <= 90){ gb.textContent = 'Bewegung / leicht'; gb.className = 'chip warn'; }
      else { gb.textContent = 'Stark bewegt / Rauschen'; gb.className = 'chip err'; }
    } else {
      $('dgGyroXYZ').textContent = '--';
      $('dgGyroSpread').textContent = '--';
    }

    // 5. Active PID & Rate Profiles
    document.querySelectorAll('.prof-btn[data-pid]').forEach(b => {
      b.classList.toggle('active', d.statusValid && Number(b.dataset.pid) === d.pidProf);
    });
    document.querySelectorAll('.prof-btn[data-rate]').forEach(b => {
      b.classList.toggle('active', d.statusValid && Number(b.dataset.rate) === d.rateProf);
    });

    // 6. UART & Setup overview
    // Measured loop time: gyro rate differs per chip (8 / 6.4 / 3.2 kHz), so 8/denom would be wrong
    const pidKhz = (d.statusValid && d.cycleUs > 0) ? (1000 / d.cycleUs).toFixed(1) + ' kHz' : '--';
    const escTxt = d.advValid ? (MOTOR_PROTOS[d.motorProto] || ('Proto #' + d.motorProto)) : '--';
    const rxTxt  = d.rxCfgValid ? (RX_PROTOS[d.rxProto] || ('RX #' + d.rxProto)) : '--';
    $('dgLoopMeta').textContent = d.statusValid ? ('Cycle ' + d.cycleUs + ' µs · CPU ' + d.cpu + '%') : '--';
    $('dgSetupPills').innerHTML =
      '<span class="dg-pill cy">ESC: ' + esc(escTxt) + '</span>' +
      '<span class="dg-pill ok">PID-Loop: ' + esc(pidKhz) + '</span>' +
      '<span class="dg-pill pu">RX: ' + esc(rxTxt) + '</span>' +
      '<span class="dg-pill ' + (d.i2cErr > 0 ? 'rd' : '') + '">I2C-Fehler: ' + d.i2cErr + '</span>';

    const ports = Array.isArray(d.ports) ? d.ports : [];
    if(d.serialValid && ports.length){
      const rows = ports.map(p => {
        const fn = decodePortFuncs(p.m);
        const badges = fn.length
          ? fn.map(([lbl, c]) => '<span class="dg-pill ' + c + '">' + esc(lbl) + '</span>').join(' ')
          : '<span class="c-mu" style="font-size:.76rem">Ungenutzt</span>';
        return '<tr><td><strong>' + esc(portName(p.id)) + '</strong></td><td><div class="dg-pill-list" style="margin:0">' + badges + '</div></td></tr>';
      }).join('');
      $('dgUartBody').innerHTML = rows;
    } else {
      $('dgUartBody').innerHTML = '<tr><td colspan="2" class="sat-empty">Lade UART-Belegung...</td></tr>';
    }
  }catch(e){
  }finally{
    diagInFlight = false; // also on the early returns (no FC / paused), or polling stops for good
  }
}

async function diagCalAcc(){
  const r = await fetch('/api/diag/cal_acc', {method:'POST'});
  showToast(await r.text(), r.ok ? 'ok' : 'err');
  if(!r.ok) return;
  for(let i = 0; i < 10; i++){
    await new Promise(res => setTimeout(res, 300));
    try{
      const st = (await (await fetch('/api/diag/cal_acc')).json()).state;
      if(st === 1) continue;
      if(st === 2) showToast('FC hat die Kalibrierung bestätigt – Quad 2 Sek. ruhig halten!', 'ok');
      else break;
      return;
    }catch(e){}
  }
  showToast('Keine Bestätigung vom FC – bitte erneut versuchen', 'err');
}

async function diagSetProfile(kind, idx){
  const r = await fetch('/api/diag/profile?' + kind + '=' + idx, {method:'POST'});
  showToast(await r.text(), r.ok ? 'ok' : 'err');
  if(r.ok) setTimeout(refreshDiag, 250);
}

const GNSS_INFO = {
  0: { name:'GPS',     cls:'g-gps'  },
  1: { name:'SBAS',    cls:'g-sbas' },
  2: { name:'Galileo', cls:'g-gal'  },
  3: { name:'BeiDou',  cls:'g-bds'  },
  4: { name:'IMES',    cls:'g-sbas' },
  5: { name:'QZSS',    cls:'g-qzss' },
  6: { name:'GLONASS', cls:'g-glo'  }
};

function resolveGnss(g, svid){
  if(GNSS_INFO[g]) return GNSS_INFO[g];
  if(svid >= 1 && svid <= 32)   return GNSS_INFO[0];
  if(svid >= 65 && svid <= 96)  return GNSS_INFO[6];
  if(svid >= 120 && svid <= 158) return GNSS_INFO[1];
  if(svid >= 193 && svid <= 197) return GNSS_INFO[5];
  if(svid >= 211 && svid <= 246) return GNSS_INFO[2];
  return { name:'CH ' + g, cls:'g-sbas' };
}

function decodeSatQuality(q){
  const ind = q & 0x07;
  const used = (q & 0x08) !== 0;
  const health = (q >> 4) & 0x03;
  if(health === 2) return { txt:'Unhealthy', cls:'bad', used };
  if(used)         return { txt:'Im Fix',    cls:'used', used:true };
  if(ind >= 4)     return { txt:'Lock',      cls:'lock', used:false };
  if(ind >= 2)     return { txt:'Erfasst',   cls:'acq',  used:false };
  if(ind === 1)    return { txt:'Suche',     cls:'',     used:false };
  return { txt:'Kein Sig.', cls:'', used:false };
}

function snrColor(cno){
  if(cno >= 35) return 'linear-gradient(90deg,#16A34A,#4ADE80)';
  if(cno >= 25) return 'linear-gradient(90deg,#0284C7,#38BDF8)';
  if(cno >= 15) return 'linear-gradient(90deg,#D97706,#FBBF24)';
  return '#475569';
}

async function refreshGpsSats(){
  try{
    const r = await fetch('/api/gps/sats');
    const d = await r.json();

    // Extended telemetry fields
    const hasFix = d.fc && d.valid && d.fix >= 1 && d.sats >= 4;
    $('gpsPos').textContent = hasFix ? (d.lat.toFixed(6) + '°, ' + d.lon.toFixed(6) + '°') : '--';
    $('gpsSpd').textContent = hasFix ? (d.speed.toFixed(1) + ' m/s · ' + Math.round(d.course) + '°') : '--';
    $('gpsPkt').textContent = d.pkt + ' · Err ' + d.err + ' · TO ' + d.to;

    const hdEl = $('gpsHdop');
    if(d.fc && d.hdop > 0){
      const hv = d.hdop / 100;
      hdEl.textContent = hv.toFixed(2);
      hdEl.className = 'v ' + (hv <= 1.5 ? 'c-ok' : (hv <= 2.5 ? 'c-cy' : 'c-am'));
    }else{
      hdEl.textContent = '--';
      hdEl.className = 'v';
    }

    const body = $('gpsSatBody');
    const strip = $('gpsConstStrip');
    const cntBadge = $('gpsSatCountBadge');
    const avgBadge = $('gpsAvgSnr');

    if(!d.fc){
      strip.innerHTML = '';
      cntBadge.textContent = 'Kein FC';
      cntBadge.className = 'chip warn';
      avgBadge.textContent = 'Ø -- dBHz';
      body.innerHTML = '<tr><td colspan="4" class="sat-empty">Kein Flight Controller per USB-C verbunden.</td></tr>';
      return;
    }

    const list = Array.isArray(d.list) ? d.list.slice() : [];
    if(!d.svValid || list.length === 0){
      strip.innerHTML = '';
      cntBadge.textContent = '0 sichtbar';
      cntBadge.className = 'chip';
      avgBadge.textContent = 'Ø -- dBHz';
      body.innerHTML = '<tr><td colspan="4" class="sat-empty">Warte auf Einzel-Satelliten-Daten (<code>MSP_GPSSVINFO</code>)...<br>Tipp: Im Freien oder am Fenster testen &ndash; ohne LiPo ggf. <strong>5V OTG</strong> einschalten.</td></tr>';
      return;
    }

    // Sort: used in fix first, then highest C/N0 signal strength, then sat ID
    list.sort((a, b) => {
      const ua = (a.q & 0x08) ? 1 : 0;
      const ub = (b.q & 0x08) ? 1 : 0;
      if(ub !== ua) return ub - ua;
      if(b.c !== a.c) return b.c - a.c;
      return a.id - b.id;
    });

    const byConst = {};
    let usedCount = 0, snrSum = 0, snrCnt = 0;
    const rowsHtml = list.map(sat => {
      const gnss = resolveGnss(sat.g, sat.id);
      const q = decodeSatQuality(sat.q);
      byConst[gnss.name] = (byConst[gnss.name] || 0) + 1;
      if(q.used) usedCount++;
      if(sat.c > 0){ snrSum += sat.c; snrCnt++; }
      const pct = Math.min(100, Math.round((sat.c / 55) * 100));
      return '<tr class="' + (q.used ? 'sat-used' : '') + '">' +
        '<td><span class="gnss-pill ' + gnss.cls + '">' + esc(gnss.name) + '</span></td>' +
        '<td class="sat-id">#' + String(sat.id).padStart(2, '0') + '</td>' +
        '<td><div class="snr-cell"><div class="snr-track"><div class="snr-bar" style="width:' + pct + '%;background:' + snrColor(sat.c) + '"></div></div><span class="snr-val">' + sat.c + ' dB</span></div></td>' +
        '<td><span class="sat-st ' + q.cls + '">' + q.txt + '</span></td>' +
      '</tr>';
    }).join('');

    body.innerHTML = rowsHtml;
    cntBadge.textContent = list.length + ' sichtbar · ' + usedCount + ' im Fix';
    cntBadge.className = 'chip ' + (usedCount >= 6 ? 'ok' : 'cy');
    avgBadge.textContent = 'Ø ' + (snrCnt > 0 ? Math.round(snrSum / snrCnt) : 0) + ' dBHz';

    strip.innerHTML = Object.keys(byConst).map(k =>
      '<span class="sat-chip">' + esc(k) + ' <b>' + byConst[k] + '</b></span>'
    ).join('');
  }catch(e){}
}

async function toggleOtg(){
  if(!st) return;
  const r = await fetch('/api/otg?on=' + (st.otgPower ? '0' : '1'), {method:'POST'});
  if(!r.ok) showToast(await r.text(), 'err');
  else showToast('5V OTG ' + (st.otgPower ? 'ausgeschaltet' : 'eingeschaltet'), 'ok');
  refresh();
}

async function triggerRxBind(){
  showToast('Sende ELRS Bind Befehl...');
  try{
    const r = await fetch('/api/rx/bind', {method:'POST'});
    const txt = await r.text();
    showToast(txt, r.ok ? 'ok' : 'err');
  }catch(e){ showToast('Bind-Befehl fehlgeschlagen', 'err'); }
  refresh();
}

async function toggleTelem(key){
  if(!st) return;
  const t = Object.assign({}, st.telem);
  t[key] = !t[key];
  const row = $('sw-' + key);
  if(row) row.classList.toggle('on', t[key]);
  const p = new URLSearchParams({
    temp: t.showFcTemp ? 1 : 0, vbat: t.showVbat ? 1 : 0, cpu: t.showCpuLoad ? 1 : 0,
    vtx: t.showVtxInfo ? 1 : 0, traf: t.showTraffic ? 1 : 0
  });
  await fetch('/api/settings/telemetry?' + p.toString(), {method:'POST'});
  refresh();
}

function toggleSysBool(key){
  if(!st || !st.sys) return;
  st.sys[key] = !st.sys[key];
  const row = $('sw-' + key);
  if(row) row.classList.toggle('on', !!st.sys[key]);
  saveSys();
}

async function saveSys(){
  const sw = (k) => ($('sw-' + k) && $('sw-' + k).classList.contains('on')) ? 1 : 0;
  const p = new URLSearchParams({
    lang: $('selLang').value,
    idle: $('selIdle').value,
    eyeStyle: $('selEyeStyle').value,
    eyeColor: $('selEyeColor').value,
    eyeSpeed: $('selEyeSpeed').value,
    emoteDur: $('selEmoteDur').value,
    idleBat: $('selIdleBat').value,
    showWifi: sw('showWifi'),
    weatherEyes: sw('weatherEyes'),
    batMood: sw('batMood'),
    bootAnim: sw('bootAnim'),
    flip: $('selFlip').value,
    otgAutoOff: sw('otgAutoOff'),
    pauseWifiOnBle: sw('pauseWifiOnBle'),
    gpsTarget: $('selGpsTarget').value,
    sleep: $('selSleep').value,
    bright: $('selBright').value,
    sdlog: $('selSdLog').value,
    soundVol: $('hidSoundVol') ? $('hidSoundVol').value : '2',
    soundSig: sw('soundSig'),
    soundBud: sw('soundBud'),
    soundTch: sw('soundTch')
  });
  await fetch('/api/settings/system?' + p.toString(), {method:'POST'});
  showToast('Einstellungen gespeichert', 'ok');
  refresh();
}

async function setSoundVol(v){
  if($('hidSoundVol')) $('hidSoundVol').value = String(v);
  document.querySelectorAll('#audVolBtns .prof-btn').forEach(b => {
    b.classList.toggle('active', Number(b.dataset.vol) === v);
  });
  await saveSys();
  if(v > 0){
    try{ await fetch('/api/audio/test?kind=0', {method:'POST'}); }catch(e){}
  }
}

async function playAudioTest(kind){
  if(st && st.sys && st.sys.soundVol === 0){
    showToast('Lautstärke ist auf Stumm – erst eine Lautstärke wählen', 'err');
    return;
  }
  try{
    await fetch('/api/audio/test?kind=' + encodeURIComponent(kind), {method:'POST'});
  }catch(e){}
}

async function saveHotspot(){
  const apSsid = $('apSsid').value.trim();
  const apPass = $('apPass').value;
  if(apPass.length > 0 && apPass.length < 8){
    showToast('Hotspot-Passwort braucht mind. 8 Zeichen (WPA2)', 'err');
    return;
  }
  const p = new URLSearchParams({apSsid, apPass});
  const r = await fetch('/api/wifi/hotspot', {method:'POST', body:p});
  showToast(await r.text(), r.ok ? 'ok' : 'err');
  $('apPass').value = '';
  refresh();
}

async function powerOffDevice(){
  if(!confirm(T('FieldBuddy jetzt sauber ausschalten?'))) return;
  try{
    const r = await fetch('/api/system/poweroff', {method:'POST'});
    showToast(await r.text(), r.ok ? 'ok' : 'err');
  }catch(e){ showToast('FieldBuddy fährt herunter...', 'ok'); }
}

async function bblDownload(eraseAfter){
  if(eraseAfter && !confirm(T('Log auf SD sichern und danach den FC-Speicher leeren? Geleert wird nur, wenn die Datei vollständig gespeichert ist.'))) return;
  const r = await fetch('/api/blackbox/download' + (eraseAfter ? '?erase=1' : ''), {method:'POST'});
  showToast(r.ok ? (eraseAfter ? 'Sichern gestartet, danach wird geleert' : 'Blackbox Download gestartet') : await r.text(), r.ok ? 'ok' : 'err');
  refresh();
}
async function bblCancel(){
  await fetch('/api/blackbox/cancel', {method:'POST'});
  showToast('Vorgang abgebrochen');
  refresh();
}
async function bblErase(){
  if(!confirm(T('FC Blackbox Dataflash wirklich komplett leeren?'))) return;
  let r = await fetch('/api/blackbox/erase', {method:'POST'});
  if(r.status === 412){
    if(!confirm(T('ACHTUNG: Dieses Log ist NICHT vollständig auf SD gesichert und geht verloren! Trotzdem leeren?'))) return;
    r = await fetch('/api/blackbox/erase?force=1', {method:'POST'});
  }
  showToast(r.ok ? 'FC Dataflash wird geleert...' : await r.text(), r.ok ? 'ok' : 'err');
  refresh();
}
async function gpsToggle(){
  await fetch('/api/gps/toggle', {method:'POST'});
  refresh();
}

function renderFileRows(files, emptyTxt){
  if(!files.length) return '<div class="c-mu" style="font-size:.84rem">' + emptyTxt + '</div>';
  return files.map(f =>
    '<div class="frow"><div class="frow-info"><div class="frow-name">' + esc(f.name) + '</div>' +
    '<div class="frow-meta">' + esc(f.path) + ' &middot; ' + fmtBytes(f.size) + '</div></div>' +
    '<a class="btn sm cy" href="/api/sd/download?path=' + encodeURIComponent(f.path) + '">Download</a></div>'
  ).join('');
}

async function loadSdFiles(){
  try{
    const r = await fetch('/api/sd/files');
    const d = await r.json();
    if(!d.mounted){
      $('sdHint').textContent = 'SD nicht gemountet (' + (d.error || 'keine SD') + ').';
      $('sdFileList').innerHTML = '<div class="c-mu" style="font-size:.84rem">Keine FAT32-SD-Karte erkannt.</div>';
      $('bblFileList').innerHTML = '<div class="c-mu" style="font-size:.84rem">Keine SD-Karte eingelegt.</div>';
      return;
    }
    $('sdHint').textContent = 'FAT32 bereit: ' + d.freeMb + ' MB frei von ' + d.totalMb + ' MB';
    const bblFiles = d.files.filter(f => f.path.startsWith('/blackbox/'));
    $('bblFileList').innerHTML = renderFileRows(bblFiles, 'Noch keine Blackbox-Logs (.BBL) auf der SD.');
    $('sdFileList').innerHTML = renderFileRows(d.files, 'Noch keine Dateien vorhanden.');
  }catch(e){
    $('sdHint').textContent = 'Fehler beim Laden der SD-Dateiliste.';
  }
}

async function sdRemount(){
  const r = await fetch('/api/sd/remount', {method:'POST'});
  showToast(await r.text(), r.ok ? 'ok' : 'err');
  refresh(); loadSdFiles();
}
async function sdFormat(){
  if(!confirm(T('ACHTUNG: MicroSD wirklich als FAT32 formatieren? ALLE Daten werden gelöscht!'))) return;
  if(!confirm(T('Letzte Bestätigung: Jetzt formatieren?'))) return;
  showToast('Formatiere MicroSD als FAT32...');
  const r = await fetch('/api/sd/format', {method:'POST'});
  showToast(await r.text(), r.ok ? 'ok' : 'err');
  refresh(); loadSdFiles();
}
async function clearDebugLog(){
  if(!confirm(T('Debug-Log (RAM & /logs/bridge.log) wirklich leeren?'))) return;
  await fetch('/api/sd/clearlog', {method:'POST'});
  showToast('Debug-Log geleert', 'ok');
  loadSdFiles();
  loadRecentLogs();
}

async function loadRecentLogs(){
  const box = $('liveLogBox');
  if(!box) return;
  try{
    const r = await fetch('/api/logs/recent');
    const txt = await r.text();
    box.textContent = txt.trim() ? txt : '(Noch keine Diagnose-Einträge seit Boot)';
    box.scrollTop = box.scrollHeight;
  }catch(e){
    box.textContent = 'Fehler beim Laden der RAM-Logs.';
  }
}

async function copyRecentLogs(){
  const box = $('liveLogBox');
  if(!box) return;
  try{
    await navigator.clipboard.writeText(box.textContent || '');
    showToast('Diagnose-Log kopiert!', 'ok');
  }catch(e){
    const r = document.createRange();
    r.selectNodeContents(box);
    const sel = window.getSelection();
    sel.removeAllRanges(); sel.addRange(r);
    showToast('Text markiert – jetzt kopieren', 'ok');
  }
}

async function scanWifi(){
  $('wifiScanStatus').textContent = 'Scanne WLAN-Netzwerke...';
  $('scanResults').innerHTML = '';
  try{
    const r = await fetch('/api/wifi/scan');
    const nets = await r.json();
    if(!nets.length){ $('wifiScanStatus').textContent = 'Keine WLANs gefunden.'; return; }
    $('wifiScanStatus').textContent = nets.length + ' Netzwerke gefunden (antippen zum Übernehmen):';
    $('scanResults').innerHTML = nets.map((n, i) =>
      '<div class="net-row" data-idx="' + i + '">' +
      '<span>' + esc(n.ssid) + '</span><span class="c-cy">' + n.rssi + ' dBm</span></div>'
    ).join('');
    $('scanResults').querySelectorAll('.net-row').forEach(el => {
      el.onclick = () => pickSsid(nets[Number(el.dataset.idx)].ssid);
    });
  }catch(e){ $('wifiScanStatus').textContent = 'WLAN-Scan fehlgeschlagen.'; }
}
function pickSsid(s){
  $('staSsid').value = s;
  showToast('SSID übernommen: ' + s);
}
async function setWifiMode(mode){
  const ssid = $('staSsid').value.trim();
  const pass = $('staPass').value;
  if(mode === 2 && !ssid){ showToast('Bitte zuerst WLAN-SSID eingeben oder scannen', 'err'); return; }
  if(mode === 0 && !confirm(T('Wi-Fi ausschalten? Die Web-Oberfläche wird dadurch getrennt.'))) return;
  const p = new URLSearchParams({mode: String(mode), ssid, pass});
  await fetch('/api/wifi/config', {method:'POST', body:p});
  if(mode === 2) showToast('Verbinde mit "' + ssid + '"... Neue IP am Display!', 'ok');
  else if(mode === 1) showToast('Hotspot aktiv (FieldBuddy / 192.168.4.1)', 'ok');
  else showToast('Wi-Fi wird ausgeschaltet...');
}

function onFilePick(){
  const inp = $('fwFile');
  if(inp.files && inp.files.length){
    $('fwFileName').textContent = inp.files[0].name + ' (' + fmtBytes(inp.files[0].size) + ')';
  }
}
let bblTransferBusy = false;
function uploadOta(){
  if(bblTransferBusy){ showToast('Blackbox-Vorgang läuft – bitte erst abwarten', 'err'); return; }
  const inp = $('fwFile');
  if(!inp.files || !inp.files.length){ showToast('Bitte zuerst eine .bin-Datei auswählen', 'err'); return; }
  const file = inp.files[0];
  const btn = $('btnUpload');
  btn.disabled = true;
  $('otaBarWrap').style.display = 'block';
  $('otaBar').style.width = '0%';
  $('otaPct').textContent = '0%';
  $('otaMsg').textContent = 'Lade Firmware hoch...';
  FieldBuddyEyes.setOtaState('flashing', 0);

  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/api/ota?size=' + encodeURIComponent(file.size), true);
  xhr.upload.onprogress = e => {
    if(e.lengthComputable){
      const p = Math.round((e.loaded / e.total) * 100);
      $('otaBar').style.width = p + '%';
      $('otaPct').textContent = p + '%';
      $('otaMsg').textContent = 'Flashe Firmware...';
      FieldBuddyEyes.setOtaState('flashing', p);
    }
  };
  xhr.onload = () => {
    if(xhr.status === 200){
      $('otaBar').style.width = '100%';
      $('otaPct').textContent = '100%';
      $('otaMsg').textContent = 'Update OK! FieldBuddy startet neu...';
      FieldBuddyEyes.setOtaState('done', 100);
      showToast('Update erfolgreich! Neustart...', 'ok');
    }else{
      $('otaMsg').textContent = 'Fehler: ' + xhr.responseText;
      FieldBuddyEyes.setOtaState('error', 0);
      showToast(xhr.responseText, 'err');
      btn.disabled = false;
    }
  };
  xhr.onerror = () => {
    $('otaMsg').textContent = 'Verbindung unterbrochen.';
    FieldBuddyEyes.setOtaState('error', 0);
    showToast('Verbindung unterbrochen', 'err');
    btn.disabled = false;
  };
  const fd = new FormData();
  fd.append('firmware', file, file.name);
  xhr.send(fd);
}

refresh();
loadSdFiles();
setInterval(refresh, 1600);
</script>
</body>
</html>
)rawliteral";

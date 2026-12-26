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

/* Progress Bars */
.pbar-wrap{margin:10px 0}
.pbar-lbl{display:flex;justify-content:space-between;font-size:.78rem;color:var(--mu);margin-bottom:5px}
.pbar-bg{height:12px;background:#05080D;border:1px solid var(--bd);border-radius:99px;overflow:hidden}
.pbar-fill{height:100%;width:0%;background:linear-gradient(90deg,var(--cy),var(--gn));transition:width .25s ease}
.pbar-fill.cy{background:linear-gradient(90deg,var(--cy),var(--ice))}
.pbar-fill.pu{background:linear-gradient(90deg,var(--pu),var(--cy))}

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
@media (max-width:600px){
  .sat-tbl th,.sat-tbl td{padding:6px 5px;font-size:.76rem}
  .gnss-pill{min-width:42px;padding:2px 5px;font-size:.66rem}
  .snr-cell{min-width:95px;gap:5px}
  .snr-val{min-width:36px;font-size:.72rem}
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
    display:grid;grid-template-columns:repeat(5,1fr);
    position:fixed;left:0;right:0;bottom:0;z-index:50;
    height:calc(var(--bnav-h) + env(safe-area-inset-bottom,0px));
    padding-bottom:env(safe-area-inset-bottom,0px);
    background:var(--header);border-top:1px solid var(--bd);
  }
  .bnav-btn{
    display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;
    background:none;border:0;color:var(--mu);font-size:.66rem;font-weight:700;
    cursor:pointer;position:relative;padding:6px 2px;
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
      <button class="nav-item" data-tab="gps" onclick="goTab('gps')">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="9"/><circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3"/></svg>
        <span>GPS Warm-Up</span>
        <span id="nbGps" class="nav-badge">AUS</span>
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

      <!-- ============== TAB 3: BLACKBOX ============== -->
      <section id="view-blackbox" class="view">
        <div class="page-head">
          <div>
            <h1>Blackbox &rarr; MicroSD</h1>
            <p>FC Dataflash direkt auf die MicroSD sichern (nummeriert als <code>BF_XXXX.BBL</code>, überschreibt nie)</p>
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
          <div class="card-h">Alle Dateien (/blackbox &amp; /logs)</div>
          <div id="sdFileList" class="flist"><div class="c-mu" style="font-size:.84rem">Lade Dateiliste...</div></div>
        </div>
      </section>

      <!-- ============== TAB 5: DISPLAY & SYSTEM ============== -->
      <section id="view-settings" class="view">
        <div class="subtabs">
          <button class="subtab active" onclick="goTab('settings')">Display &amp; System</button>
          <button class="subtab" onclick="goTab('wifi')">WLAN &amp; OTA</button>
        </div>

        <div class="page-head">
          <div>
            <h1>Display &amp; System</h1>
            <p>Synchronisiert in Echtzeit mit dem FieldBuddy-Touchscreen (gespeichert im NVS)</p>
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
                <label>FieldBuddy-Augen Idle</label>
                <select id="selIdle" onchange="saveSys()">
                  <option value="0">AUS / OFF</option>
                  <option value="10">10 Sekunden</option>
                  <option value="30">30 Sekunden</option>
                  <option value="60">60 Sekunden</option>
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
                <label>SD Debug-Logging</label>
                <select id="selSdLog" onchange="saveSys()">
                  <option value="1">AN / ON</option>
                  <option value="0">AUS / OFF</option>
                </select>
              </div>
            </div>
            <div class="actions" style="margin-top:14px;padding-top:12px;border-top:1px solid var(--bd);justify-content:space-between;align-items:center">
              <span style="font-size:.76rem;color:var(--mu)">Oder seitlichen Power-Knopf ~1,5 s halten</span>
              <button class="btn rd" onclick="powerOffDevice()">FieldBuddy ausschalten</button>
            </div>
          </div>
        </div>
      </section>

      <!-- ============== TAB 6: WLAN & OTA UPDATE ============== -->
      <section id="view-wifi" class="view">
        <div class="subtabs">
          <button class="subtab" onclick="goTab('settings')">Display &amp; System</button>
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
            <div id="scanResults" class="net-list"></div>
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
    <button class="bnav-btn" data-mtab="blackbox" onclick="goTab('blackbox')">
      <span id="mdotBbl" class="bnav-dot"></span>
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M4 19h16M4 15l4-5 4 3 4-6 4 4"/></svg>
      <span>Blackbox</span>
    </button>
    <button class="bnav-btn" data-mtab="sd" onclick="goTab('sd')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M6 2h9l5 5v15a1 1 0 0 1-1 1H6a1 1 0 0 1-1-1V3a1 1 0 0 1 1-1z"/><path d="M9 6v4M12 6v4M15 6v4"/></svg>
      <span>SD-Karte</span>
    </button>
    <button class="bnav-btn" data-mtab="setup" onclick="goTab('settings')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09a1.65 1.65 0 0 0-1-1.51 1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09a1.65 1.65 0 0 0 1.51-1 1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9c.26.6.85 1 1.51 1H21a2 2 0 1 1 0 4h-.09c-.66 0-1.25.4-1.51 1z"/></svg>
      <span>Setup</span>
    </button>
  </nav>

</div>

<!-- FULLSCREEN FIELDBUDDY EYES OVERLAY -->
<div id="eyesModal" class="eyes-modal" onclick="closeEyesModal()">
  <canvas id="eyesFull" width="320" height="240"></canvas>
  <div class="eyes-modal-hint">FieldBuddy &middot; Tippen oder klicken zum Schließen</div>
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
  const mKey = (tab === 'settings' || tab === 'wifi') ? 'setup' : tab;
  document.querySelectorAll('.bnav-btn').forEach(b => {
    b.classList.toggle('active', b.dataset.mtab === mKey);
  });

  if(tab === 'sd' || tab === 'blackbox') loadSdFiles();
  if(tab === 'gps') refreshGpsSats();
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

  let batPct = 100, charging = false, fcConnected = false, fcLabel = '', wifiInd = 0;
  let gx = 0, gy = 0, tx = 0, ty = 0;
  let open = 1, blinking = false, dblBlink = false, blinkStart = 0;
  let mood = 'normal';
  let thinkSide = 1; // +1 = squinting left / raised right, -1 = mirrored
  let lastT = performance.now();
  let nextGaze = lastT + 900, nextBlink = lastT + 1800;

  function rnd(min, max){ return min + Math.random() * (max - min); }

  function getTier(){
    if(charging) return 'charging';
    if(batPct < 0 || batPct > 20) return 'normal';
    if(batPct >= 10) return 'grumpy';
    if(batPct > 5) return 'angry';
    return 'scared';
  }

  function isThinking(tier){
    return fcConnected && tier !== 'scared';
  }

  function setState(pct, chg, fcConn, fcName, wMode, wConn){
    const prevFc = fcConnected;
    batPct = (typeof pct === 'number') ? pct : 100;
    charging = !!chg;
    fcConnected = !!fcConn;
    fcLabel = fcName || '';
    if(wMode === 1) wifiInd = 1;
    else if(wMode === 2) wifiInd = wConn ? 2 : 3;
    else wifiInd = 0;
    if(fcConnected !== prevFc){
      nextGaze = performance.now() + 120;
    }

    const tier = getTier();
    const p = PAL[tier];
    let moodTxt = p.mood;
    if(isThinking(tier)){
      moodTxt = 'Nachdenklich' + (fcLabel ? (' · ' + fcLabel) : ' (FC aktiv)');
    }
    const sm = $('sideMood'), mm = $('mobMood');
    if(sm){ sm.textContent = moodTxt; sm.className = 'bot-mood ' + p.cls; }
    if(mm){ mm.textContent = moodTxt; mm.className = 'mob-bot-mood ' + p.cls; }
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
    nextGaze = now + (tier === 'angry' ? rnd(900,2200) : rnd(1100,3200));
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
    const p = PAL[tier];

    if(h > 14){
      ctx.fillStyle = p.out; roundRectPath(ctx, x-3, y-3, w+6, h+6, r+3); ctx.fill();
      ctx.fillStyle = p.mid; roundRectPath(ctx, x-1, y-1, w+2, h+2, r+1); ctx.fill();
    }
    ctx.fillStyle = p.core; roundRectPath(ctx, x, y, w, h, r); ctx.fill();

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

  function renderToCanvas(canvas, now, tier){
    if(!canvas || canvas.offsetParent === null) return;
    const ctx = canvas.getContext('2d');
    ctx.fillStyle = '#000';
    ctx.fillRect(0, 0, 320, 240);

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

    const hasWifi = wifiInd > 0;
    const baseCy  = hasWifi ? 136 : 124;
    const effGy   = hasWifi ? Math.max(-14, gy + breathY + shY) : (gy + breathY + shY);

    const lcx = 160 - 49 + gx + shX;
    const rcx = 160 + 49 + gx + shX;
    const ecy = baseCy + effGy;

    drawOneEye(ctx, lcx, ecy, lw, 122 * lhs * open, tier, thinking, false);
    drawOneEye(ctx, rcx, ecy, rw, 122 * rhs * open, tier, thinking, true);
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

    // Battery % ONLY at <= 5% (matching CoreS3)
    if(tier === 'scared' && batPct >= 0){
      const pct = Math.min(5, batPct);
      ctx.fillStyle = (Math.floor(now / 450) % 2 === 0) ? '#FF453A' : '#7A1814';
      ctx.font = 'bold 20px system-ui, sans-serif';
      ctx.textAlign = 'right';
      ctx.textBaseline = 'top';
      ctx.fillText(pct + '%', 310, 8);
    }
  }

  function tick(now){
    const tier = getTier();
    let dt = (now - lastT) / 1000;
    if(dt < 0.001) dt = 0.001; if(dt > 0.1) dt = 0.1;
    lastT = now;

    if(now >= nextGaze) scheduleGaze(now, tier);
    const spd = (tier === 'scared') ? 15.0 : (isThinking(tier) ? 7.5 : 11.5);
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
    requestAnimationFrame(tick);
  }

  requestAnimationFrame(tick);
  return { setState };
})();

/* ================= LIVE TELEMETRY & CONTROLS ================= */
async function refresh(){
  try{
    const r = await fetch('/api/status');
    const s = await r.json();
    st = s;

    FieldBuddyEyes.setState(s.battery, s.charging, s.fcConnected, s.fcTarget || s.fcName, s.wifiMode, s.wifiConnected);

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
    const capped = Math.min(12, s.fcConnected ? s.gpsSats : 0);
    $('gpsBar').style.width = Math.round((capped / 12) * 100) + '%';
    $('gpsPctLbl').textContent = capped + ' / 12';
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
    $('btnBblErase').style.display = s.bblBusy ? 'none' : '';
    $('btnBblCancel').style.display = s.bblBusy ? '' : 'none';
    $('btnBblDl').disabled = !(s.fcConnected && !s.bleConnected && s.sdMounted && s.flashSupported && s.flashUsed > 0);
    $('btnBblErase').disabled = !(s.fcConnected && !s.bleConnected && s.flashSupported && s.flashTotal > 0);

    // SD Badge
    $('sdBadge').textContent = s.sdMounted ? ('FAT32 · ' + s.sdFreeMb + ' MB frei') : 'Nicht gemountet';
    $('sdBadge').className = 'chip ' + (s.sdMounted ? 'ok' : 'warn');

    // Sync Settings without clobbering open dropdowns
    ['showFcTemp','showVbat','showCpuLoad','showVtxInfo','showTraffic'].forEach(k => {
      const row = $('sw-' + k);
      if(row) row.classList.toggle('on', !!s.telem[k]);
    });
    setSelectSafe('selLang', s.sys.lang);
    setSelectSafe('selIdle', s.sys.idle);
    setSelectSafe('selSleep', s.sys.sleep);
    setSelectSafe('selBright', s.sys.bright);
    setSelectSafe('selSdLog', s.sys.sdLog ? 1 : 0);
    if(!ssidInit && s.savedSsid){
      $('staSsid').value = s.savedSsid;
      ssidInit = true;
    }
    if(activeTab === 'gps') refreshGpsSats();
  }catch(e){}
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

async function saveSys(){
  const p = new URLSearchParams({
    lang: $('selLang').value, idle: $('selIdle').value,
    sleep: $('selSleep').value,
    bright: $('selBright').value, sdlog: $('selSdLog').value
  });
  await fetch('/api/settings/system?' + p.toString(), {method:'POST'});
  showToast('Einstellungen gespeichert', 'ok');
  refresh();
}

async function powerOffDevice(){
  if(!confirm('FieldBuddy jetzt sauber ausschalten?')) return;
  try{
    const r = await fetch('/api/system/poweroff', {method:'POST'});
    showToast(await r.text(), r.ok ? 'ok' : 'err');
  }catch(e){ showToast('FieldBuddy fährt herunter...', 'ok'); }
}

async function bblDownload(){
  const r = await fetch('/api/blackbox/download', {method:'POST'});
  showToast(r.ok ? 'Blackbox Download gestartet' : await r.text(), r.ok ? 'ok' : 'err');
  refresh();
}
async function bblCancel(){
  await fetch('/api/blackbox/cancel', {method:'POST'});
  showToast('Vorgang abgebrochen');
  refresh();
}
async function bblErase(){
  if(!confirm('FC Blackbox Dataflash wirklich komplett leeren?')) return;
  const r = await fetch('/api/blackbox/erase', {method:'POST'});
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
  if(!confirm('ACHTUNG: MicroSD wirklich als FAT32 formatieren? ALLE Daten werden gelöscht!')) return;
  if(!confirm('Letzte Bestätigung: Jetzt formatieren?')) return;
  showToast('Formatiere MicroSD als FAT32...');
  const r = await fetch('/api/sd/format', {method:'POST'});
  showToast(await r.text(), r.ok ? 'ok' : 'err');
  refresh(); loadSdFiles();
}
async function clearDebugLog(){
  if(!confirm('Debug-Log (/logs/bridge.log) wirklich leeren?')) return;
  await fetch('/api/sd/clearlog', {method:'POST'});
  showToast('Debug-Log geleert', 'ok');
  loadSdFiles();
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
  if(mode === 0 && !confirm('Wi-Fi ausschalten? Die Web-Oberfläche wird dadurch getrennt.')) return;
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
function uploadOta(){
  const inp = $('fwFile');
  if(!inp.files || !inp.files.length){ showToast('Bitte zuerst eine .bin-Datei auswählen', 'err'); return; }
  const file = inp.files[0];
  const btn = $('btnUpload');
  btn.disabled = true;
  $('otaBarWrap').style.display = 'block';
  $('otaBar').style.width = '0%';
  $('otaPct').textContent = '0%';
  $('otaMsg').textContent = 'Lade Firmware hoch...';

  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/api/ota', true);
  xhr.upload.onprogress = e => {
    if(e.lengthComputable){
      const p = Math.round((e.loaded / e.total) * 100);
      $('otaBar').style.width = p + '%';
      $('otaPct').textContent = p + '%';
      $('otaMsg').textContent = 'Flashe Firmware...';
    }
  };
  xhr.onload = () => {
    if(xhr.status === 200){
      $('otaBar').style.width = '100%';
      $('otaPct').textContent = '100%';
      $('otaMsg').textContent = 'Update OK! FieldBuddy startet neu...';
      showToast('Update erfolgreich! Neustart...', 'ok');
    }else{
      $('otaMsg').textContent = 'Fehler: ' + xhr.responseText;
      showToast(xhr.responseText, 'err');
      btn.disabled = false;
    }
  };
  xhr.onerror = () => {
    $('otaMsg').textContent = 'Verbindung unterbrochen.';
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

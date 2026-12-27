#include "i18n.h"

namespace {

const UiStrings STR_DE = {
    "de", "Deutsch",

    "MENÜ", "< ZUR.", "HAUPTMENÜ", "BLACKBOX → SD", "GPS WARM-UP", "WETTER", "SD-KARTE", "TELEMETRIE", "SYSTEM", "DISPLAY & IDLE", "WI-FI", "BESTÄTIGEN",

    "VERBUNDEN", "WARTET", "BEREIT", "AKTIV", "VERBUNDEN", "SUCHE...", "TCP AKTIV", "AP AKTIV",
    "Telemetrie aus (Tippen = Konfig)",
    "MODUS", "FC TEMP", "BLACKBOX", "AUF SD", "ELRS", "BIND", "SUCHE...", "GEBUNDEN", "5V OTG OUT", "AN", "AUS",

    "BRIDGE", "Live Status",
    "BLACKBOX", "FC → SD",
    "GPS", "Warm-Up",
    "WETTER", "FPV Flug",
    "SD-KARTE", "FAT32 OK", "Keine SD",
    "TELEMETRIE", "Ein / Aus",
    "SYSTEM", "Sprache & Co.",

    "FC: Nicht verbunden",
    "FC Flash: Lese Info...",
    "FC: Kein Dataflash",
    "MicroSD: Keine SD-Karte",
    "Erst FPV App trennen!",
    "Speichert unter /blackbox/BF_XXXX.BBL",
    "Web-Download: http://192.168.4.1",
    "VORGANG LÄUFT", "ABBRECHEN",
    "BLACKBOX LOG", "AUF SD LADEN",
    "FC DATAFLASH", "FC LEEREN",

    "SUCHE SATS...", "2D FIX", "3D FIX", "GPS BEREIT!",
    "Kein GPS-Signal (4V5 / 5V OTG?)",
    "ZEIT", "WARM-UP STARTEN", "WARM-UP BEENDEN",
    "GPS WARM-UP", "WARM-UP LÄUFT",
    "SATS GEFUNDEN!", "SATS VERLOREN", "PAUSIERT",

    "FLUG OK", "WINDIG", "WARNUNG", "AKTUALISIEREN", "LADE WETTER...",
    "Kein Ort (in Web-UI setzen)", "WLAN mit Internet nötig",
    "Gerade eben", "vor %um", "Wind", "Böen", "Regen",

    "SD nicht gemountet",
    "Karte einstecken & Erkennen / FAT32",
    "Download via Wi-Fi: http://192.168.4.1",
    "KARTE", "ERKENNEN", "DEBUG LOG", "FORMAT", "FAT32",
    "Frei: %s | %u BBL",
    "Debug-Log: %s",

    "FC Temperatur (°C)",
    "LiPo Spannung (VBAT)",
    "FC CPU-Last (%)",
    "VTX Band / Power",
    "RX / TX Traffic",

    "Sprache",
    "Wi-Fi",
    "Display & Idle",
    "Idle-Modus",
    "Augen-Design", {"GLATT", "MATRIX", "CRT-FPV", "NEON", "OPTIK", "PUPILL.", "PUNKTE"},
    "Augenfarbe", {"EISBLAU", "GRÜN", "LILA", "AMBER", "PINK", "WEISS"},
    "Schlummermodus",
    "SD Debug-Logging",
    "Helligkeit",
    "Rotation",
    "NIEDRIG", "MITTEL", "HELL",

    "AUS", "HOTSPOT", "WLAN",
    "Verbinde mit WLAN...", "Verbunden", "Hotspot aktiv",
    "Wi-Fi aus (spart Akku)",
    "Tippe auf WLAN zum Scannen",
    "WI-FI", "EIGENES", "NETZWERK",
    "WLAN WÄHLEN", "Suche Netzwerke...", "Keine WLANs gefunden", "SCANNEN",
    "PASSWORT", "VERBINDEN", "Tippen = Netz wechseln",

    "SD als FAT32 formatieren?",
    "ALLE Daten auf der MicroSD werden gelöscht!",
    "Vorgang dauert einige Sekunden.",
    "JA, FORMAT.",
    "FC Dataflash löschen?",
    "Alle Blackbox-Logs auf dem FC löschen!",
    "Vorher auf SD sichern empfohlen.",
    "JA, LEEREN",
    "ZURÜCK", "ABBRECHEN", "ACHTUNG",

    "Initialisiere SD & USB...",
    "Wechsle Funkmodus...", "Starte Bluetooth BLE", "Starte Wi-Fi AP",
    "Externes 5V aktiv!", "OTG 5V bleibt AUS",
    "MicroSD prüfen", "Suche SD-Karte...",
    "SD-Karte bereit!", "SD nicht erkannt",
    "Formatiere FAT32...", "Bitte SD nicht entfernen!",
    "Formatierung OK!", "SD bereit (FAT32)",
    "Format fehlgeschlagen",
    "ELRS Bind aktiv!", "Funke jetzt in Bind-Modus",
    "Bind nicht möglich", "RX / BF prüfen (CRSF / SPI)",
    "Bitte zuerst FC verbinden", "Gesendet (keine FC-Antwort)",
    "ELRS gebunden!", "Funksignal aktiv", "Kein RX-Signal (60s)"
};

const UiStrings STR_EN = {
    "en", "English",

    "MENU", "< BACK", "MAIN MENU", "BLACKBOX → SD", "GPS WARM-UP", "WEATHER", "SD CARD", "TELEMETRY", "SYSTEM", "DISPLAY & IDLE", "WI-FI", "CONFIRM",

    "CONNECTED", "WAITING", "READY", "ACTIVE", "LINKED", "ADVERTISING", "TCP LINKED", "AP ACTIVE",
    "Telemetry hidden (Tap to config)",
    "MODE", "FC TEMP", "BLACKBOX", "TO SD", "ELRS", "BIND", "WAITING...", "BOUND!", "5V OTG OUT", "ON", "OFF",

    "BRIDGE", "Live Status",
    "BLACKBOX", "FC → SD",
    "GPS", "Warm-Up",
    "WEATHER", "FPV Flight",
    "SD CARD", "FAT32 OK", "No SD",
    "TELEMETRY", "Show / Hide",
    "SYSTEM", "Lang & Setup",

    "FC: Not connected",
    "FC Flash: Reading...",
    "FC: No Dataflash",
    "MicroSD: No SD card",
    "Disconnect FC App first!",
    "Saves to /blackbox/BF_XXXX.BBL",
    "Web download: http://192.168.4.1",
    "IN PROGRESS", "CANCEL",
    "BLACKBOX LOG", "SAVE TO SD",
    "FC DATAFLASH", "ERASE FC",

    "SEARCHING...", "2D FIX", "3D FIX", "GPS READY!",
    "No GPS signal (check 4V5 / 5V OTG)",
    "TIME", "START WARM-UP", "STOP WARM-UP",
    "GPS WARM-UP", "WARM-UP ACTIVE",
    "SATS FOUND!", "SATS LOST", "STOPPED",

    "FLY OK", "WINDY", "WARNING", "REFRESH", "LOADING...",
    "No location (set in Web-UI)", "Needs Wi-Fi with Internet",
    "Just now", "%um ago", "Wind", "Gusts", "Rain",

    "SD not mounted",
    "Insert card & tap Detect or FAT32",
    "Wi-Fi download: http://192.168.4.1",
    "CARD", "DETECT", "DEBUG LOG", "FORMAT", "FAT32",
    "Free: %s | %u BBL",
    "Debug log: %s",

    "FC Temperature (°C)",
    "LiPo Voltage (VBAT)",
    "FC CPU Load (%)",
    "VTX Band / Power",
    "RX / TX Traffic",

    "Language",
    "Wi-Fi",
    "Display & Idle",
    "Idle Mode",
    "Eye Design", {"SMOOTH", "MATRIX", "CRT-FPV", "NEON", "HUD-CAM", "PUPILS", "DOTS"},
    "Eye Color", {"ICE", "GREEN", "PURPLE", "AMBER", "PINK", "WHITE"},
    "Sleep Mode",
    "SD Debug Logging",
    "Brightness",
    "Rotation",
    "LOW", "MED", "HIGH",

    "OFF", "HOTSPOT", "WI-FI",
    "Connecting Wi-Fi...", "Connected", "Hotspot active",
    "Wi-Fi off (saves battery)",
    "Tap WI-FI to scan networks",
    "WI-FI", "HOTSPOT", "NETWORK",
    "SELECT WI-FI", "Scanning networks...", "No networks found", "RESCAN",
    "PASSWORD", "CONNECT", "Tap card = change Wi-Fi",

    "Format SD as FAT32?",
    "ALL data on the MicroSD will be erased!",
    "This takes a few seconds.",
    "YES, FORMAT",
    "Erase FC Dataflash?",
    "All Blackbox logs on FC will be erased!",
    "Save to SD card first recommended.",
    "YES, ERASE",
    "BACK", "CANCEL", "WARNING",

    "Initializing SD & USB...",
    "Switching radio...", "Starting Bluetooth BLE", "Starting Wi-Fi AP",
    "External 5V active!", "5V OTG stays OFF",
    "Checking MicroSD", "Detecting SD card...",
    "SD card ready!", "SD not detected",
    "Formatting FAT32...", "Do not remove SD card!",
    "Format complete!", "SD ready (FAT32)",
    "Format failed",
    "ELRS Bind active!", "Put radio in Bind mode now",
    "Bind not supported", "Check RX / BF (CRSF / SPI)",
    "Connect FC via USB first", "Sent (no FC reply)",
    "ELRS Bound!", "Radio link active", "No RX signal (60s)"
};

const UiStrings STR_ES = {
    "es", "Español",

    "MENÚ", "< ATRÁS", "MENÚ PRINCIPAL", "BLACKBOX → SD", "GPS WARM-UP", "CLIMA", "TARJETA SD", "TELEMETRÍA", "SISTEMA", "PANTALLA / IDLE", "WI-FI", "CONFIRMAR",

    "CONECTADO", "ESPERANDO", "LISTO", "ACTIVO", "ENLAZADO", "ANUNCIANDO", "TCP ACTIVO", "AP ACTIVO",
    "Telemetría oculta (Tocar = Config)",
    "MODO", "TEMP FC", "BLACKBOX", "A SD", "ELRS", "BIND", "BUSCANDO", "ENLAZADO", "SALIDA 5V", "SÍ", "NO",

    "BRIDGE", "Estado",
    "BLACKBOX", "FC → SD",
    "GPS", "Calentar",
    "CLIMA", "Vuelo FPV",
    "SD CARD", "FAT32 OK", "Sin SD",
    "TELEMETRÍA", "Ver / Ocultar",
    "SISTEMA", "Idioma / Luz",

    "FC: No conectado",
    "Flash FC: Leyendo...",
    "FC: Sin Dataflash",
    "MicroSD: Sin tarjeta",
    "¡Desconecta la App FC primero!",
    "Guarda en /blackbox/BF_XXXX.BBL",
    "Descarga web: http://192.168.4.1",
    "EN PROGRESO", "CANCELAR",
    "LOG BLACKBOX", "GUARDAR SD",
    "FLASH FC", "BORRAR FC",

    "BUSCANDO...", "FIX 2D", "FIX 3D", "¡GPS LISTO!",
    "Sin señal GPS (¿4V5 / 5V OTG?)",
    "TIEMPO", "INICIAR WARM-UP", "DETENER WARM-UP",
    "GPS WARM-UP", "EN CURSO",
    "¡SATS ENCONTR.!", "SATS PERDIDOS", "DETENIDO",

    "APTO", "VIENTO", "AVISO", "ACTUALIZAR", "CARGANDO...",
    "Sin ubicación (ver Web-UI)", "Requiere Wi-Fi con Internet",
    "Ahora", "hace %um", "Viento", "Rachas", "Lluvia",

    "SD no montada",
    "Inserta SD y pulsa Detectar o FAT32",
    "Descarga Wi-Fi: http://192.168.4.1",
    "TARJETA", "DETECTAR", "LOG DEBUG", "FORMATO", "FAT32",
    "Libre: %s | %u BBL",
    "Log debug: %s",

    "Temperatura FC (°C)",
    "Voltaje LiPo (VBAT)",
    "Carga CPU FC (%)",
    "Banda / Pot. VTX",
    "Tráfico RX / TX",

    "Idioma",
    "Wi-Fi",
    "Pantalla & Idle",
    "Modo Idle",
    "Diseño ojos", {"SUAVE", "MATRIZ", "CRT-FPV", "NEON", "OPTICA", "PUPILAS", "PUNTOS"},
    "Color ojos", {"HIELO", "VERDE", "LILA", "ÁMBAR", "ROSA", "BLANCO"},
    "Modo Reposo",
    "Registro SD Debug",
    "Brillo pantalla",
    "Rotación",
    "BAJO", "MEDIO", "ALTO",

    "NO", "HOTSPOT", "RED",
    "Conectando Wi-Fi...", "Conectado", "Hotspot activo",
    "Wi-Fi apagado (ahorra batería)",
    "Pulsa RED para buscar Wi-Fi",
    "WI-FI", "PUNTO AP", "RED WI-FI",
    "ELEGIR WI-FI", "Buscando redes...", "Sin redes Wi-Fi", "ESCANEAR",
    "CLAVE", "CONECTAR", "Tocar = cambiar red",

    "¿Formatear SD en FAT32?",
    "¡Se borrarán TODOS los datos de la SD!",
    "Esto tardará unos segundos.",
    "SÍ, FORMAT.",
    "¿Borrar flash del FC?",
    "¡Se borrarán todos los logs del FC!",
    "Guarda primero en la SD.",
    "SÍ, BORRAR",
    "ATRÁS", "CANCELAR", "ATENCIÓN",

    "Iniciando SD y USB...",
    "Cambiando radio...", "Iniciando Bluetooth BLE", "Iniciando Wi-Fi AP",
    "¡5V externo activo!", "5V OTG sigue APAGADO",
    "Revisando MicroSD", "Buscando tarjeta SD...",
    "¡SD lista!", "SD no detectada",
    "Formateando FAT32...", "¡No retires la tarjeta!",
    "¡Formato OK!", "SD lista (FAT32)",
    "Error de formato",
    "¡Bind ELRS activo!", "Pon la emisora en modo Bind",
    "Bind no soportado", "Revisar RX / BF (CRSF / SPI)",
    "Conecta el FC primero", "Enviado (sin respuesta FC)",
    "¡ELRS Enlazado!", "Señal de radio activa", "Sin señal RX (60s)"
};

const UiStrings STR_ZH = {
    "zh", "中文",

    "菜单", "< 返回", "主菜单", "黑匣子 → SD", "GPS 预热", "飞行天气", "SD卡管理", "遥测显示", "系统设置", "显示与待机", "WI-FI", "确认操作",

    "已连接", "等待飞控", "就绪", "传输中", "已配对", "广播中", "TCP已连", "热点开启",
    "遥测已隐藏 (点击配置)",
    "模式", "飞控温度", "黑匣子", "存到SD", "ELRS", "对频", "等待中", "已对频!", "5V供电", "开", "关",

    "无线桥接", "实时状态",
    "黑匣子", "飞控 → SD",
    "GPS 搜星", "地面预热",
    "飞行天气", "风速降雨",
    "SD卡", "FAT32 就绪", "无SD卡",
    "遥测显示", "开关选项",
    "系统设置", "语言与屏幕",

    "飞控: 未连接",
    "飞控闪存: 读取中...",
    "飞控: 无内置闪存",
    "MicroSD: 未检测到SD卡",
    "请先断开调参 App 连接!",
    "保存路径: /blackbox/BF_XXXX.BBL",
    "Wi-Fi下载: http://192.168.4.1",
    "正在执行", "取消",
    "黑匣子日志", "保存到SD卡",
    "飞控闪存", "清空飞控",

    "搜星中...", "2D 定位", "3D 定位", "GPS 就绪!",
    "无GPS数据 (检查4V5供电/5V OTG)",
    "耗时", "开始预热", "停止预热",
    "GPS 预热", "预热进行中",
    "已发现卫星!", "卫星丢失", "未开始",

    "适飞", "有风", "警示", "刷新天气", "获取中...",
    "未设置地点 (请在网页设置)", "需连接联网 Wi-Fi",
    "刚刚", "%u分钟前", "风速", "阵风", "降水",

    "SD卡未挂载",
    "插入SD卡后点击检测或格式化FAT32",
    "Wi-Fi下载: http://192.168.4.1",
    "存储卡", "重新检测", "调试日志", "格式化", "FAT32",
    "可用: %s | %u 个日志",
    "调试日志: %s",

    "飞控温度 (°C)",
    "电池电压 (VBAT)",
    "飞控 CPU 负载 (%)",
    "图传频段 / 功率 (VTX)",
    "收发流量 (RX / TX)",

    "界面语言",
    "Wi-Fi",
    "显示与待机",
    "待机模式",
    "眼睛样式", {"平滑", "点阵", "复古CRT", "霓虹", "镜头", "萌眼", "圆点"},
    "眼睛颜色", {"冰蓝", "翠绿", "霓紫", "琥珀", "粉红", "纯白"},
    "休眠省电模式",
    "SD卡调试日志",
    "屏幕亮度",
    "屏幕旋转",
    "低", "中", "高",

    "关", "热点", "Wi-Fi",
    "正在连接 Wi-Fi...", "已连接", "热点已开启",
    "Wi-Fi 已关闭 (省电)",
    "点击 Wi-Fi 扫描附近网络",
    "无线", "自建热点", "加入网络",
    "选择 Wi-Fi", "正在扫描网络...", "未发现 Wi-Fi 网络", "重新扫描",
    "输入密码", "连接", "点击卡片 = 切换网络",

    "格式化SD卡为 FAT32?",
    "将清除 MicroSD 卡上的所有数据!",
    "此过程需要几秒钟，请勿拔卡。",
    "确认格式化",
    "清空飞控黑匣子?",
    "将删除飞控闪存中的全部日志!",
    "建议先保存到SD卡。",
    "确认清空",
    "返回", "取消", "警告",

    "正在初始化 SD 与 USB...",
    "正在切换无线模式...", "启动蓝牙 BLE", "启动 Wi-Fi 热点",
    "检测到外部 5V!", "OTG 5V 保持关闭",
    "检测 MicroSD", "正在扫描SD卡...",
    "SD卡已就绪!", "未检测到SD卡",
    "正在格式化 FAT32...", "请勿拔出SD卡!",
    "格式化成功!", "SD卡已就绪 (FAT32)",
    "格式化失败",
    "ELRS 对频已启动!", "请将遥控器进入对频模式",
    "无法启动对频", "请检查接收机 (CRSF / SPI)",
    "请先通过 USB 连接飞控", "已发送 (飞控无响应)",
    "ELRS 对频成功!", "遥控信号已连接", "未检测到信号 (60s)"
};

} // namespace

const UiStrings& getUiStrings(AppConfig::Language lang) {
    switch (lang) {
        case AppConfig::Language::EN: return STR_EN;
        case AppConfig::Language::ES: return STR_ES;
        case AppConfig::Language::ZH: return STR_ZH;
        case AppConfig::Language::DE:
        default:                      return STR_DE;
    }
}

const char* getLangCode(AppConfig::Language lang) {
    return getUiStrings(lang).langCode;
}

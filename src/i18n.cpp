#include "i18n.h"

#include <stdio.h>
#include <string.h>

namespace {

const UiStrings STR_DE = {
    "de", "Deutsch",

    "MENÜ", "< ZUR.", "HAUPTMENÜ", "BLACKBOX → SD", "GPS WARM-UP", "WETTER", "QUAD-DIAGNOSE", "SD-KARTE", "TELEMETRIE", "SYSTEM", "DISPLAY & IDLE", "WI-FI", "BESTÄTIGEN",

    "VERBUNDEN", "WARTET", "BEREIT", "AKTIV", "VERBUNDEN", "SUCHE...", "TCP AKTIV", "AP AKTIV",
    "Telemetrie aus (Tippen = Konfig)",
    "MODUS", "FC TEMP", "BLACKBOX", "AUF SD", "ELRS", "BIND", "SUCHE...", "GEBUNDEN", "5V OTG OUT", "AN", "AUS",

    "BRIDGE", "Live Status",
    "BLACKBOX", "FC → SD",
    "GPS", "Warm-Up",
    "WETTER", "FPV Flug",
    "WI-FI",
    "SD-Karte", "FAT32 OK", "Keine SD",
    "Telemetrie", "Ein / Aus",
    "SYSTEM", "Setup & SD",

    "QUAD", "DIAGNOSE",
    "AMPEL", "Arming",
    "RC & MODI", "Sticks/AUX",
    "GYRO/LAGE", "Crash-Chk",
    "ACC KAL.", "Eben 1x",
    "PROFILE", "PID / Rate",
    "UART/INFO", "Ports/ESC",
    "PRE-FLIGHT OK", "HINWEISE", "BLOCKIERT",
    "ACC KALIBRIEREN", "Quad eben & ruhig halten", "Acc kalibriert (2s)!",
    "Bitte FC per USB verbinden", "Erst Betaflight-App trennen",

    "FC: Nicht verbunden",
    "FC Flash: Lese Info...",
    "FC: Kein Dataflash",
    "MicroSD: Keine SD-Karte",
    "Erst FPV App trennen!",
    "Speichert auf SD unter /blackbox",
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
    "ELRS gebunden!", "Funksignal aktiv", "Kein RX-Signal (60s)",

    "AUDIO", "Audio", "Lautstärke",
    "AUS", "LEISE", "MITTEL", "LAUT",
    "Signaltöne (Feld)", "Buddy-Stimme", "Touch-Klicks",
    "Test-Ton abspielen", "TEST",

    "Log ist NICHT auf SD gesichert!",
    "EMPFOHLEN", "SICHERN & LEEREN",
    "Keine Bestätigung vom FC",

    {"N", "NO", "O", "SO", "S", "SW", "W", "NW"},

    "OK - Keine Blocker", "Lese FC-Status...", "Lese IMU...", "Lese UART-Ports...",
    "SENSOREN", "LIPO / STROM", "USB (kein LiPo)", "%u%% belegt",
    "Modi: Schalter an der Funke testen", "PID-PROFIL", "RATE-PROFIL", "AKTIV", "WAHL"
};

const UiStrings STR_EN = {
    "en", "English",

    "MENU", "< BACK", "MAIN MENU", "BLACKBOX → SD", "GPS WARM-UP", "WEATHER", "QUAD DIAG", "SD CARD", "TELEMETRY", "SYSTEM", "DISPLAY & IDLE", "WI-FI", "CONFIRM",

    "CONNECTED", "WAITING", "READY", "ACTIVE", "LINKED", "ADVERTISING", "TCP LINKED", "AP ACTIVE",
    "Telemetry hidden (Tap to config)",
    "MODE", "FC TEMP", "BLACKBOX", "TO SD", "ELRS", "BIND", "WAITING...", "BOUND!", "5V OTG OUT", "ON", "OFF",

    "BRIDGE", "Live Status",
    "BLACKBOX", "FC → SD",
    "GPS", "Warm-Up",
    "WEATHER", "FPV Flight",
    "WI-FI",
    "SD Card", "FAT32 OK", "No SD",
    "Telemetry", "Show / Hide",
    "SYSTEM", "Setup & SD",

    "QUAD", "DIAG",
    "PRE-FLIGHT", "Arming",
    "RC & MODES", "Sticks/AUX",
    "GYRO/TILT", "Crash-Chk",
    "ACC CAL", "Level 1x",
    "PROFILES", "PID / Rate",
    "UART/INFO", "Ports/ESC",
    "PRE-FLIGHT OK", "CHECK", "BLOCKED",
    "CALIBRATE ACC", "Place quad flat & still", "Acc calibrating (2s)!",
    "Connect FC via USB first", "Disconnect FC App first",

    "FC: Not connected",
    "FC Flash: Reading...",
    "FC: No Dataflash",
    "MicroSD: No SD card",
    "Disconnect FC App first!",
    "Saves to /blackbox on the SD card",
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
    "ELRS Bound!", "Radio link active", "No RX signal (60s)",

    "AUDIO", "Audio", "Volume",
    "OFF", "LOW", "MED", "HIGH",
    "Field Signals", "Buddy Voice", "Touch Clicks",
    "Play Test Tone", "TEST",

    "Log is NOT saved to SD!",
    "RECOMMENDED", "SAVE & ERASE",
    "No confirmation from FC",

    {"N", "NE", "E", "SE", "S", "SW", "W", "NW"},

    "OK - No blockers", "Reading FC status...", "Reading IMU...", "Reading UART ports...",
    "SENSORS", "LIPO / CURRENT", "USB (no LiPo)", "%u%% used",
    "Modes: flip switches on your radio", "PID PROFILE", "RATE PROFILE", "ACTIVE", "SELECT"
};

const UiStrings STR_ES = {
    "es", "Español",

    "MENÚ", "< ATRÁS", "MENÚ PRINCIPAL", "BLACKBOX → SD", "GPS WARM-UP", "CLIMA", "DIAGNÓSTICO", "TARJETA SD", "TELEMETRÍA", "SISTEMA", "PANTALLA / IDLE", "WI-FI", "CONFIRMAR",

    "CONECTADO", "ESPERANDO", "LISTO", "ACTIVO", "ENLAZADO", "ANUNCIANDO", "TCP ACTIVO", "AP ACTIVO",
    "Telemetría oculta (Tocar = Config)",
    "MODO", "TEMP FC", "BLACKBOX", "A SD", "ELRS", "BIND", "BUSCANDO", "ENLAZADO", "SALIDA 5V", "SÍ", "NO",

    "BRIDGE", "Estado",
    "BLACKBOX", "FC → SD",
    "GPS", "Calentar",
    "CLIMA", "Vuelo FPV",
    "WI-FI",
    "Tarjeta SD", "FAT32 OK", "Sin SD",
    "Telemetría", "Ver / Ocultar",
    "SISTEMA", "Ajustes/SD",

    "QUAD", "DIAG.",
    "PRE-VUELO", "Arming",
    "RC / MODOS", "Sticks/AUX",
    "GIRO/NIVEL", "Crash-Chk",
    "CAL. ACC", "Nivel 1x",
    "PERFILES", "PID / Rate",
    "UART/INFO", "Puertos",
    "PRE-VUELO OK", "REVISAR", "BLOQUEADO",
    "CALIBRAR ACC", "Pon el dron plano y quieto", "¡Calibrando Acc (2s)!",
    "Conecta el FC por USB", "Desconecta la App FC",

    "FC: No conectado",
    "Flash FC: Leyendo...",
    "FC: Sin Dataflash",
    "MicroSD: Sin tarjeta",
    "¡Desconecta la App FC primero!",
    "Guarda en /blackbox de la SD",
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
    "¡ELRS Enlazado!", "Señal de radio activa", "Sin señal RX (60s)",

    "AUDIO", "Audio", "Volumen",
    "NO", "BAJO", "MEDIO", "ALTO",
    "Señales campo", "Voz Buddy", "Clics táctil",
    "Probar sonido", "TEST",

    "¡Log NO guardado en la SD!",
    "RECOMENDADO", "GUARDAR Y BORRAR",
    "Sin confirmación del FC",

    {"N", "NE", "E", "SE", "S", "SO", "O", "NO"},

    "OK - Sin bloqueos", "Leyendo estado FC...", "Leyendo IMU...", "Leyendo UART...",
    "SENSORES", "LIPO / CORRIENTE", "USB (sin LiPo)", "%u%% usado",
    "Modos: prueba los interruptores", "PERFIL PID", "PERFIL RATE", "ACTIVO", "ELEGIR"
};

const UiStrings STR_ZH = {
    "zh", "中文",

    "菜单", "< 返回", "主菜单", "黑匣子 → SD", "GPS 预热", "飞行天气", "飞控诊断", "SD卡管理", "遥测显示", "系统设置", "显示与待机", "WI-FI", "确认操作",

    "已连接", "等待飞控", "就绪", "传输中", "已配对", "广播中", "TCP已连", "热点开启",
    "遥测已隐藏 (点击配置)",
    "模式", "飞控温度", "黑匣子", "存到SD", "ELRS", "对频", "等待中", "已对频!", "5V供电", "开", "关",

    "无线桥接", "实时状态",
    "黑匣子", "飞控 → SD",
    "GPS 搜星", "地面预热",
    "飞行天气", "风速降雨",
    "WI-FI",
    "SD卡", "FAT32 就绪", "无SD卡",
    "遥测显示", "开关选项",
    "系统设置", "设置与SD",

    "飞控", "诊断",
    "起飞检查", "解锁状态",
    "遥控通道", "摇杆/模式",
    "姿态陀螺", "炸机检测",
    "水平校准", "一键校准",
    "参数配置", "PID / Rate",
    "串口配置", "端口/电调",
    "检查正常", "注意检查", "无法解锁",
    "校准加速度计", "将飞机平放并保持静止", "正在校准 (约2秒)!",
    "请先通过USB连接飞控", "请先断开调参App连接",

    "飞控: 未连接",
    "飞控闪存: 读取中...",
    "飞控: 无内置闪存",
    "MicroSD: 未检测到SD卡",
    "请先断开调参 App 连接!",
    "保存到SD卡 /blackbox 目录",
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
    "ELRS 对频成功!", "遥控信号已连接", "未检测到信号 (60s)",

    "音频", "音频", "音量",
    "静音", "低", "中", "高",
    "外场提示音", "Buddy 语音", "触屏点击音",
    "播放测试音", "测试",

    "日志尚未保存到SD卡!",
    "推荐", "保存并清空",
    "飞控未确认",

    {"北", "东北", "东", "东南", "南", "西南", "西", "西北"},

    "正常 - 无解锁限制", "正在读取飞控状态...", "正在读取 IMU...", "正在读取串口...",
    "传感器", "电池 / 电流", "USB (无电池)", "已用 %u%%",
    "模式: 请拨动遥控器开关测试", "PID 参数组", "RATE 参数组", "使用中", "选择"
};

// '*' stands for a variable part (file name, percentage, card type) that is copied as it is
struct MsgEntry {
    const char* key;
    const char* text[4]; // DE, EN, ES, ZH
};

constexpr MsgEntry MESSAGES[] = {
    // Blackbox
    {"Bereit", {"Bereit", "Ready", "Listo", "就绪"}},
    {"Kein FC verbunden", {"Kein FC verbunden", "No FC connected", "FC no conectado", "飞控未连接"}},
    {"Keine SD-Karte gemountet", {"Keine SD-Karte erkannt", "No SD card detected", "Tarjeta SD no detectada", "未检测到SD卡"}},
    {"FC Flash ist leer (0 B)", {"FC-Flash ist leer (0 B)", "FC flash is empty (0 B)", "Flash del FC vacía (0 B)", "飞控闪存为空 (0 B)"}},
    {"Zu wenig Platz auf SD", {"Zu wenig Platz auf der SD", "Not enough space on SD", "Espacio insuficiente en la SD", "SD卡空间不足"}},
    {"Kein Dateiname frei", {"Kein Dateiname frei", "No free file name", "Sin nombre de archivo libre", "没有可用的文件名"}},
    {"Datei existiert bereits!", {"Datei existiert bereits!", "File already exists!", "¡El archivo ya existe!", "文件已存在!"}},
    {"SD-Datei oeffnen fehlgeschl.", {"SD-Datei lässt sich nicht öffnen", "Cannot open file on SD", "No se puede abrir el archivo", "无法打开SD卡文件"}},
    {"SD-Schreibfehler!", {"SD-Schreibfehler!", "SD write error!", "¡Error al escribir en la SD!", "SD卡写入错误!"}},
    {"Lade *...", {"Sichere *...", "Saving *...", "Guardando *...", "正在保存 *..."}},
    {"Gespeichert: *", {"Gespeichert: *", "Saved: *", "Guardado: *", "已保存: *"}},
    {"Loesche FC Dataflash...", {"Lösche FC-Dataflash...", "Erasing FC dataflash...", "Borrando flash del FC...", "正在清空飞控闪存..."}},
    {"FC Dataflash geleert!", {"FC-Dataflash geleert!", "FC dataflash erased!", "¡Flash del FC borrada!", "飞控闪存已清空!"}},
    {"Abgebrochen", {"Abgebrochen", "Canceled", "Cancelado", "已取消"}},
    {"Fehler", {"Fehler", "Error", "Error", "错误"}},
    {"FC Verbindung getrennt!", {"Verbindung zum FC getrennt!", "FC disconnected!", "¡FC desconectado!", "飞控连接已断开!"}},
    {"MSP Timeout beim Lesen", {"FC antwortet nicht (Lesen)", "FC not responding (read)", "El FC no responde (lectura)", "读取超时: 飞控无响应"}},
    {"Erase Timeout (>45s)", {"Löschen dauert zu lange (>45 s)", "Erase timed out (>45 s)", "Tiempo de borrado agotado (>45 s)", "清空超时 (>45秒)"}},
    {"Unvollstaendig (*) - FC nicht loeschen!", {"Unvollständig (*) - FC nicht löschen!", "Incomplete (*) - do not erase the FC!", "Incompleto (*) - ¡no borres el FC!", "未完成 (*) - 请勿清空飞控!"}},
    // SD card
    {"Bereit (FAT32)", {"Bereit (FAT32)", "Ready (FAT32)", "Lista (FAT32)", "就绪 (FAT32)"}},
    {"SPI Treiber Fehler", {"SPI-Treiberfehler", "SPI driver error", "Error del driver SPI", "SPI 驱动错误"}},
    {"Keine SD am SPI (Pin 4)", {"Keine SD-Karte gefunden", "No SD card found", "No se encontró ninguna SD", "未找到SD卡"}},
    {"*: kein FAT32!", {"*: kein FAT32!", "*: not FAT32!", "*: ¡no es FAT32!", "*: 不是 FAT32!"}},
    {"SD Init fehlgeschlagen", {"SD-Start fehlgeschlagen", "SD init failed", "Error al iniciar la SD", "SD卡初始化失败"}},
    {"Kein RAM fuer Format", {"Zu wenig RAM zum Formatieren", "Not enough RAM to format", "RAM insuficiente para formatear", "内存不足，无法格式化"}},
    {"Format Fehler (*)", {"Formatierfehler (*)", "Format error (*)", "Error de formato (*)", "格式化错误 (*)"}},
    {"Mount nach Format fail", {"Formatiert, aber nicht lesbar", "Formatted, but not readable", "Formateada, pero no legible", "已格式化，但无法读取"}},
    // Weather (narrow card)
    {"Verbindung fehlgeschlagen", {"Keine Verbindung", "No connection", "Sin conexión", "连接失败"}},
    {"Parse-Fehler", {"Ungültige Daten", "Invalid data", "Datos no válidos", "数据无效"}},
    // Firmware update
    {"STARTE UPDATE...", {"STARTE UPDATE...", "STARTING UPDATE...", "INICIANDO...", "开始更新..."}},
    {"UPDATE OK! NEUSTART...", {"UPDATE OK! NEUSTART...", "UPDATE OK! RESTARTING...", "¡LISTO! REINICIANDO...", "更新成功! 正在重启..."}},
    {"OTA FEHLER!", {"UPDATE-FEHLER!", "UPDATE FAILED!", "¡ERROR AL ACTUALIZAR!", "更新失败!"}},
};

} // namespace

const char* localizeMsg(AppConfig::Language lang, const char* msg, char* buf, size_t bufSize) {
    if (!msg || !buf || bufSize == 0) {
        return msg ? msg : "";
    }
    const uint8_t li = static_cast<uint8_t>(lang);
    const size_t msgLen = strlen(msg);
    for (const auto& e : MESSAGES) {
        const char* text = e.text[li < 4 ? li : 0];
        const char* star = strchr(e.key, '*');
        if (!star) {
            if (strcmp(e.key, msg) == 0) return text;
            continue;
        }
        const size_t pre = static_cast<size_t>(star - e.key);
        const size_t suf = strlen(star + 1);
        if (msgLen <= pre + suf || strncmp(msg, e.key, pre) != 0 ||
            strcmp(msg + msgLen - suf, star + 1) != 0) {
            continue;
        }
        const char* slot = strchr(text, '*');
        snprintf(buf, bufSize, "%.*s%.*s%s", static_cast<int>(slot - text), text,
                 static_cast<int>(msgLen - pre - suf), msg + pre, slot + 1);
        return buf;
    }
    return msg;
}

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

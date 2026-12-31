#pragma once
// 设备上报字段名 -> 中文名称映射 (UTF-8)
// 查找顺序: 完整路径(去掉 _ - . 空格并转小写) -> 叶子字段 -> "前缀+编号+后缀" 模式 -> 保持原名
// 例: pv_power -> 光伏功率, battery.soc -> 电池电量, pv1_power -> PV1 功率, pv2_voltage -> PV2 电压

struct FieldCnEntry { const char* key; const char* cn; };

// key 均为规范化后的形式: 小写、无分隔符
static const FieldCnEntry FIELD_CN[] = {
  // ---- 光伏 / 直流 / 交流 ----
  {"pvpower", "光伏功率"},
  {"pvpowertotal", "光伏总功率"},
  {"pvtotpower", "光伏总功率"},
  {"pvvoltage", "光伏电压"},
  {"pvcurrent", "光伏电流"},
  {"pvenergy", "光伏发电量"},
  {"pvtoday", "今日发电量"},
  {"pvtodayenergy", "今日发电量"},
  {"pvtodaygeneration", "今日发电量"},
  {"pvtotenergy", "累计发电量"},
  {"pvtotalenergy", "累计发电量"},
  {"pvtotal", "累计发电量"},
  {"pvtotalgeneration", "累计发电量"},
  {"pvgeneration", "光伏发电量"},
  {"pvgenerationtoday", "今日发电量"},
  {"pvgenerationtotal", "累计发电量"},
  {"pvyield", "光伏发电量"},
  {"pvoutput", "光伏输出"},
  {"pvoutputpower", "光伏输出功率"},
  {"solarpower", "光伏功率"},
  {"solarenergy", "光伏发电量"},
  {"solarvoltage", "光伏电压"},
  {"solarcurrent", "光伏电流"},
  {"pvinpower", "光伏输入功率"},
  {"pvinputpower", "光伏输入功率"},
  {"pvinputvoltage", "光伏输入电压"},
  {"pvinputcurrent", "光伏输入电流"},
  {"mpptpower", "MPPT 功率"},
  {"mpptvoltage", "MPPT 电压"},
  {"mpptcurrent", "MPPT 电流"},
  {"dcdcpower", "直流功率"},
  {"dcpower", "直流功率"},
  {"dcvoltage", "直流电压"},
  {"dccurrent", "直流电流"},
  {"acpower", "交流功率"},
  {"acvoltage", "交流电压"},
  {"accurrent", "交流电流"},
  {"acfrequency", "交流频率"},
  {"acinputpower", "交流输入功率"},
  {"acoutputpower", "交流输出功率"},
  {"outputpower", "输出功率"},
  {"outputvoltage", "输出电压"},
  {"outputcurrent", "输出电流"},
  {"outputfrequency", "输出频率"},
  {"outputenergy", "输出电量"},
  {"apparentpower", "视在功率"},
  {"reactivepower", "无功功率"},
  {"powerfactor", "功率因数"},
  {"pf", "功率因数"},
  {"efficiency", "效率"},
  {"voltage", "电压"},
  {"current", "电流"},
  {"power", "功率"},
  {"frequency", "频率"},
  {"freq", "频率"},
  {"energy", "电量"},
  {"temp", "温度"},
  {"temperature", "温度"},

  // ---- 电池 / BMS ----
  {"batterysoc", "电池电量"},
  {"batterypower", "电池功率"},
  {"batteryvoltage", "电池电压"},
  {"batterycurrent", "电池电流"},
  {"batterytemp", "电池温度"},
  {"batterytemperature", "电池温度"},
  {"batteryenergy", "电池能量"},
  {"batterycapacity", "电池容量"},
  {"batterystatus", "电池状态"},
  {"batterymode", "电池模式"},
  {"batterysoh", "电池健康度"},
  {"batterycharge", "电池充电"},
  {"batterydischarge", "电池放电"},
  {"batterychargepower", "电池充电功率"},
  {"batterydischargepower", "电池放电功率"},
  {"batterytotalcharge", "累计充电量"},
  {"batterytotaldischarge", "累计放电量"},
  {"batterycycles", "电池循环次数"},
  {"batterycyclecount", "电池循环次数"},
  {"batterysn", "电池序列号"},
  {"batterytype", "电池类型"},
  {"bmsvoltage", "电池电压"},
  {"bmscurrent", "电池电流"},
  {"bmssoc", "电池电量"},
  {"bmstemp", "电池温度"},
  {"bmstemperature", "电池温度"},
  {"bmspower", "电池功率"},
  {"batpower", "电池功率"},
  {"batvoltage", "电池电压"},
  {"batcurrent", "电池电流"},
  {"batsoc", "电池电量"},
  {"battemp", "电池温度"},
  {"battemperature", "电池温度"},
  {"batenergy", "电池能量"},
  {"soc", "电池电量"},
  {"soh", "电池健康度"},
  {"chargepower", "充电功率"},
  {"dischargepower", "放电功率"},
  {"cycles", "循环次数"},

  // ---- 电网 / 电表 ----
  {"gridpower", "电网功率"},
  {"gridvoltage", "电网电压"},
  {"gridcurrent", "电网电流"},
  {"gridfrequency", "电网频率"},
  {"gridfreq", "电网频率"},
  {"gridenergy", "电网电量"},
  {"gridimport", "购电量"},
  {"gridexport", "上网电量"},
  {"gridimportpower", "购电功率"},
  {"gridexportpower", "上网功率"},
  {"gridfeedin", "上网电量"},
  {"gridfeedinpower", "上网功率"},
  {"gridfeedinenergy", "上网电量"},
  {"gridbuy", "购电量"},
  {"gridbuyenergy", "购电量"},
  {"gridsell", "上网电量"},
  {"gridsellenergy", "上网电量"},
  {"gridtoday", "今日电网电量"},
  {"gridtotal", "累计电网电量"},
  {"gridstatus", "电网状态"},
  {"meterpower", "电表功率"},
  {"metervoltage", "电表电压"},
  {"metercurrent", "电表电流"},
  {"meterenergy", "电表电量"},
  {"meterfrequency", "电表频率"},
  {"meterfreq", "电表频率"},
  {"ctpower", "互感器功率"},
  {"pccpower", "并网点功率"},
  {"exportpower", "上网功率"},
  {"importpower", "购电功率"},
  {"feedinpower", "上网功率"},
  {"feedinenergy", "上网电量"},
  {"buypower", "购电功率"},
  {"sellpower", "上网功率"},
  {"feedin", "上网电量"},
  {"export", "上网电量"},
  {"import", "购电量"},

  // ---- 负载 / 备电 ----
  {"loadpower", "负载功率"},
  {"loadvoltage", "负载电压"},
  {"loadcurrent", "负载电流"},
  {"loadenergy", "用电量"},
  {"loadtoday", "今日用电量"},
  {"loadtotal", "累计用电量"},
  {"loadconsumption", "用电量"},
  {"homepower", "家庭负载功率"},
  {"houseload", "家庭负载"},
  {"houseloadpower", "家庭负载功率"},
  {"homeload", "家庭负载"},
  {"homeloadpower", "家庭负载功率"},
  {"consumption", "用电量"},
  {"consumptionpower", "用电功率"},
  {"consumptionenergy", "用电量"},
  {"consumptiontoday", "今日用电量"},
  {"consumptiontotal", "累计用电量"},
  {"usepower", "用电功率"},
  {"useenergy", "用电量"},
  {"backuppower", "备电功率"},
  {"backupvoltage", "备电电压"},
  {"backupcurrent", "备电电流"},
  {"epspower", "EPS 功率"},
  {"epsvoltage", "EPS 电压"},
  {"epscurrent", "EPS 电流"},
  {"epsfrequency", "EPS 频率"},
  {"upspower", "UPS 功率"},

  // ---- 电量汇总 ----
  {"energytotal", "累计发电量"},
  {"totalenergy", "累计发电量"},
  {"totalgeneration", "累计发电量"},
  {"generationtotal", "累计发电量"},
  {"generationtoday", "今日发电量"},
  {"todayenergy", "今日发电量"},
  {"todaygeneration", "今日发电量"},
  {"todayyield", "今日发电量"},
  {"monthenergy", "本月发电量"},
  {"monthgeneration", "本月发电量"},
  {"yearenergy", "本年发电量"},
  {"yeargeneration", "本年发电量"},
  {"totalcharge", "累计充电量"},
  {"totaldischarge", "累计放电量"},
  {"totalload", "累计用电量"},
  {"totalloadenergy", "累计用电量"},
  {"totalpower", "总功率"},
  {"totalyield", "累计发电量"},
  {"today", "今日"},
  {"total", "累计"},

  // ---- 设备 / 系统状态 ----
  {"deviceid", "设备 ID"},
  {"devicesn", "设备序列号"},
  {"sn", "序列号"},
  {"serialnumber", "序列号"},
  {"model", "设备型号"},
  {"devicemodel", "设备型号"},
  {"devicename", "设备名称"},
  {"devicetype", "设备类型"},
  {"firmware", "固件版本"},
  {"firmwareversion", "固件版本"},
  {"softwareversion", "软件版本"},
  {"hardwareversion", "硬件版本"},
  {"version", "版本"},
  {"online", "在线"},
  {"isonline", "在线"},
  {"offline", "离线"},
  {"status", "状态"},
  {"statustext", "状态说明"},
  {"workmode", "工作模式"},
  {"workstatus", "工作状态"},
  {"mode", "模式"},
  {"runningmode", "运行模式"},
  {"fault", "故障"},
  {"faultcode", "故障代码"},
  {"error", "错误"},
  {"errormsg", "错误信息"},
  {"errormessage", "错误信息"},
  {"alarm", "告警"},
  {"alarmcode", "告警代码"},
  {"alarmstatus", "告警状态"},
  {"warning", "告警"},
  {"warn", "告警"},
  {"invertertemp", "逆变器温度"},
  {"invertertemperature", "逆变器温度"},
  {"heatsinktemp", "散热器温度"},
  {"heatsinktemperature", "散热器温度"},
  {"innertemp", "内部温度"},
  {"internaltemp", "内部温度"},
  {"ambienttemp", "环境温度"},
  {"ambienttemperature", "环境温度"},
  {"runtime", "运行时间"},
  {"uptime", "运行时长"},
  {"timestamp", "时间戳"},
  {"time", "时间"},
  {"updatetime", "更新时间"},
  {"lastupdate", "最后更新时间"},
  {"lastupdatetime", "最后更新时间"},
  {"servertime", "服务器时间"},
  {"signal", "信号强度"},
  {"rssi", "信号强度"},
  {"ip", "IP 地址"},
  {"mac", "MAC 地址"},
  {"ratedpower", "额定功率"},
  {"maxpower", "最大功率"},
  {"nominalpower", "额定功率"},
  {"capacity", "容量"},
  {"ratedcapacity", "额定容量"},
  {"phases", "相数"},
  {"phaseavoltage", "A 相电压"},
  {"phasebvoltage", "B 相电压"},
  {"phasecvoltage", "C 相电压"},
  {"phaseacurrent", "A 相电流"},
  {"phasebcurrent", "B 相电流"},
  {"phaseccurrent", "C 相电流"},
  {"phaseapower", "A 相功率"},
  {"phasebpower", "B 相功率"},
  {"phasecpower", "C 相功率"},

  // ---- 实际设备字段 (techfine 逆变器 / ddsu666 电表 / jikong BMS) ----
  // 逆变器
  {"acchargeswitch", "交流充电开关"},
  {"autoreturnfirstpage", "自动返回首页"},
  {"batterycellcount", "电池串数"},
  {"batterychargecurrent", "电池充电电流"},
  {"batterydischargecurrent", "电池放电电流"},
  {"bmscommcontrol", "BMS 通信控制"},
  {"bmslowautostartsoc", "BMS 低电自启电量"},
  {"bmslowsoc", "BMS 低电阈值"},
  {"bmsreturnbatterymodesoc", "切回电池模式电量"},
  {"bmsreturngridmodesoc", "切回电网模式电量"},
  {"boosttemp", "升压温度"},
  {"busvoltage", "母线电压"},
  {"buzzerfunction", "蜂鸣器开关"},
  {"chargepriorityorder", "充电优先级"},
  {"chargetotalswitch", "充电总开关"},
  {"dcrectifiertemp", "整流器温度"},
  {"devicetime", "设备时间"},
  {"ecofunction", "节能模式"},
  {"env", "设备平台"},
  {"fan1speed", "风扇1转速"},
  {"fan1status", "风扇1状态"},
  {"fan2speed", "风扇2转速"},
  {"fan2status", "风扇2状态"},
  {"floatchargevoltage", "浮充电压"},
  {"gridcurrentdirection", "电网电流方向"},
  {"gridinputrange", "电网输入范围"},
  {"gridlossfrequencyhigh", "电网过频阈值"},
  {"gridlossfrequencylow", "电网欠频阈值"},
  {"gridlossvoltagehigh", "电网过压阈值"},
  {"gridlossvoltagelow", "电网欠压阈值"},
  {"gridmaxchargecurrent", "电网最大充电电流"},
  {"gridtiecurrent", "并网电流"},
  {"gridtiefunction", "并网功能"},
  {"inductorcurrent", "电感电流"},
  {"inputsourceprompt", "输入源提示"},
  {"inverterchargecurrent", "逆变器充电电流"},
  {"lcdbacklight", "屏幕背光"},
  {"lithiumactivateswitch", "锂电激活开关"},
  {"lithiumactivatestatus", "锂电激活状态"},
  {"lowvoltagelockvoltage", "低压锁定电压"},
  {"maxtemp", "最高温度"},
  {"maxtotalchargecurrent", "最大总充电电流"},
  {"mppt2tempcontrolmode", "MPPT2 温控模式"},
  {"mppttempcontrolmode", "MPPT 温控模式"},
  {"otherflags", "其他标志"},
  {"outputactivepower", "输出有功功率"},
  {"outputapparentpower", "输出视在功率"},
  {"outputdccomponent", "输出直流分量"},
  {"outputloadpercent", "输出负载率"},
  {"outputmode", "输出模式"},
  {"outputsetfrequency", "输出设定频率"},
  {"outputsetvoltage", "输出设定电压"},
  {"overtemprestart", "过温重启"},
  {"overloadbypass", "过载旁路"},
  {"overloadrestart", "过载重启"},
  {"pvfeedpriority", "光伏优先"},
  {"pvgridprotocol", "光伏并网协议"},
  {"pvtemp", "光伏温度"},
  {"returnbatteryvoltage", "回切电池电压"},
  {"returngridvoltage", "回切电网电压"},
  {"solarchargeswitch", "光伏充电开关"},
  {"strongchargevoltage", "强充电压"},
  {"techfinemodel", "逆变器型号"},
  {"todaygenkwh", "今日发电量"},
  {"transformertemp", "变压器温度"},
  {"wifirssi", "Wi-Fi 信号"},
  {"yesterdaygenkwh", "昨日发电量"},
  // 电表
  {"activepower", "有功功率"},
  {"electricityprice", "电价"},
  {"negativeenergy", "反向电量"},
  {"todayconsumption", "今日用电量"},
  {"todaynegativeconsumption", "今日反向电量"},
  {"yesterdayconsumption", "昨日用电量"},
  // 电池 / BMS
  {"balancecurrent", "均衡电流"},
  {"balanceon", "均衡开关"},
  {"balancestatus", "均衡状态"},
  {"bmsname", "BMS 名称"},
  {"canprotocol", "CAN 协议"},
  {"canprotocolsenabled", "已启用 CAN 协议"},
  {"cellcount", "电芯数量"},
  {"celltemps", "单体温度"},
  {"cellvoltage", "单体电压"},
  {"cellvoltages", "单体电压"},
  {"celltemp", "单体温度"},
  {"chargeon", "充电开关"},
  {"chargestatus", "充电状态"},
  {"collectpaused", "采集暂停"},
  {"connectmac", "连接 MAC"},
  {"continuouschargecurrent", "持续充电电流"},
  {"continuousdischargecurrent", "持续放电电流"},
  {"cyclecap", "循环容量"},
  {"cyclecount", "循环次数"},
  {"dischargeon", "放电开关"},
  {"dischargestatus", "放电状态"},
  {"emergencytime", "急停时间"},
  {"errors", "错误信息"},
  {"floatchargeon", "浮充开关"},
  {"fullchargecapacity", "满充容量"},
  {"heatcurrent", "加热电流"},
  {"heatstate", "加热状态"},
  {"logbook", "日志"},
  {"maxvoltagediff", "最大压差"},
  {"mostemp", "MOS 温度"},
  {"pclmoduledisabled", "PCL 模块禁用"},
  {"pclmodulesta", "PCL 模块状态"},
  {"rcvholdtime", "RCV 保持时间"},
  {"readfailures", "读取失败"},
  {"remainingcapacity", "剩余容量"},
  {"rfvholdtime", "RFV 保持时间"},
  {"slaveaddress", "从机地址"},
  {"smartsleepvoltage", "智能休眠电压"},
  {"todaychargekwh", "今日充电量"},
  {"todaycyclecap", "今日循环容量"},
  {"todaydischargekwh", "今日放电量"},
  {"todayenergydate", "今日电量日期"},
  {"uart1protocol", "UART1 协议"},
  {"uart1protocolsenabled", "已启用 UART1 协议"},
  {"uart3protocol", "UART3 协议"},
  {"uart3protocolsenabled", "已启用 UART3 协议"},
  {"uplink", "上行链路"},
  {"volbalantrig", "均衡触发压差"},
  {"volcellov", "单体过压"},
  {"volcellovpr", "单体过压恢复"},
  {"volcelluv", "单体欠压"},
  {"volcelluvpr", "单体欠压恢复"},
  {"volreqcharge", "请求充电电压"},
  {"volreqfloat", "请求浮充电压"},
  {"volsoc0", "SOC 0% 电压"},
  {"volsoc100", "SOC 100% 电压"},
  {"volstartbalan", "开始均衡电压"},
};

// 带编号字段的前缀 / 后缀词表
struct FieldCnPart { const char* key; const char* cn; };

static const FieldCnPart FIELD_CN_PREFIX[] = {
  {"pv", "PV"}, {"solar", "光伏"}, {"bat", "电池"}, {"battery", "电池"}, {"bms", "电池"},
  {"mppt", "MPPT"}, {"string", "组串"}, {"phase", "相"}, {"cell", "电芯"},
  {"inverter", "逆变器"}, {"load", "负载"}, {"grid", "电网"}, {"meter", "电表"},
  {"eps", "EPS"}, {"ups", "UPS"},
};

static const FieldCnPart FIELD_CN_SUFFIX[] = {
  {"power", "功率"}, {"voltage", "电压"}, {"current", "电流"}, {"temp", "温度"},
  {"temperature", "温度"}, {"soc", "电量"}, {"soh", "健康度"}, {"energy", "电量"},
  {"freq", "频率"}, {"frequency", "频率"}, {"status", "状态"}, {"mode", "模式"},
  {"charge", "充电"}, {"discharge", "放电"},
};

static String cnNormalizeKey(const String& s) {
  String out;
  out.reserve(s.length());
  for (size_t i = 0; i < s.length(); ++i) {
    char c = s[i];
    if (c == '_' || c == '-' || c == ' ' || c == '.') continue;
    if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    out += c;
  }
  return out;
}

static const char* cnLookupExact(const String& n) {
  for (size_t i = 0; i < sizeof(FIELD_CN) / sizeof(FIELD_CN[0]); ++i) {
    if (n == FIELD_CN[i].key) return FIELD_CN[i].cn;
  }
  return nullptr;
}

static const char* cnLookupPart(const FieldCnPart* tab, size_t n, const String& k) {
  for (size_t i = 0; i < n; ++i) {
    if (k == tab[i].key) return tab[i].cn;
  }
  return nullptr;
}

// 把接口返回的字段路径翻译成中文名称；找不到映射时返回原字段名
static String cnFieldName(const String& path) {
  if (!path.length()) return path;
  String full = cnNormalizeKey(path);
  const char* hit = cnLookupExact(full);
  if (hit) return String(hit);

  int dot = path.lastIndexOf('.');
  String leaf = (dot >= 0) ? cnNormalizeKey(path.substring(dot + 1)) : full;
  if (dot >= 0) {
    hit = cnLookupExact(leaf);
    if (hit) return String(hit);
  }

  // 数组展开字段: cellVoltages.1 -> 单体电压 1
  {
    int len = (int)full.length();
    int e = len;
    while (e > 0 && full[e - 1] >= '0' && full[e - 1] <= '9') --e;
    if (e > 0 && e < len) {
      String base = full.substring(0, e);
      hit = cnLookupExact(base);
      if (hit) return String(hit) + " " + full.substring(e);
    }
  }

  // 模式: 前缀 + 编号 + 后缀, 例如 pv1_power / battery2_temp / mppt1_voltage
  int d0 = -1, d1 = -1;
  for (int i = 0; i < (int)leaf.length(); ++i) {
    char c = leaf[i];
    if (c >= '0' && c <= '9') {
      if (d0 < 0) d0 = i;
      d1 = i;
    } else if (d0 >= 0) {
      break;
    }
  }
  if (d0 > 0) {
    String pre = leaf.substring(0, d0);
    String num = leaf.substring(d0, d1 + 1);
    String suf = leaf.substring(d1 + 1);
    const char* pc = cnLookupPart(FIELD_CN_PREFIX, sizeof(FIELD_CN_PREFIX) / sizeof(FIELD_CN_PREFIX[0]), pre);
    const char* sc = suf.length()
        ? cnLookupPart(FIELD_CN_SUFFIX, sizeof(FIELD_CN_SUFFIX) / sizeof(FIELD_CN_SUFFIX[0]), suf)
        : nullptr;
    if (pc && (!suf.length() || sc)) {
      String r = String(pc) + num;
      if (sc) { r += " "; r += sc; }
      return r;
    }
  }
  return path;
}

import 'package:flutter/material.dart';
import '../models/dashboard_snapshot.dart';
import '../models/threshold_config.dart';

class SettingsScreen extends StatefulWidget {
  final DashboardSnapshot snapshot;
  final Future<void> Function(ThresholdConfig cfg) onSaveThresholds;
  final Future<void> Function() onResetThresholds;
  final Future<void> Function(bool enabled) onTogglePush;
  final Future<void> Function(bool enabled) onToggleSimulator;
  final Future<void> Function() onCaptureLeaf;
  final Future<void> Function() onToggleConnection;
  final String serverUrl;
  final Future<void> Function(String url) onChangeServerUrl;

  const SettingsScreen({
    super.key,
    required this.snapshot,
    required this.onSaveThresholds,
    required this.onResetThresholds,
    required this.onTogglePush,
    required this.onToggleSimulator,
    required this.onCaptureLeaf,
    required this.onToggleConnection,
    required this.serverUrl,
    required this.onChangeServerUrl,
  });

  @override
  State<SettingsScreen> createState() => _SettingsScreenState();
}

class _SettingsScreenState extends State<SettingsScreen> {
  late double _tempHigh;
  late double _tempLow;
  late double _soilDry;
  late double _soilWet;
  late double _airLow;
  late double _airHigh;
  late final TextEditingController _serverCtrl;

  @override
  void initState() {
    super.initState();
    _serverCtrl = TextEditingController(text: widget.serverUrl);
    _syncFromProps();
  }

  @override
  void dispose() {
    _serverCtrl.dispose();
    super.dispose();
  }

  @override
  void didUpdateWidget(covariant SettingsScreen oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (oldWidget.snapshot.thresholds != widget.snapshot.thresholds) {
      _syncFromProps();
    }
  }

  void _syncFromProps() {
    final t = widget.snapshot.thresholds;
    _tempHigh = t.tempHigh;
    _tempLow = t.tempLow;
    _soilDry = t.soilDry;
    _soilWet = t.soilWet;
    _airLow = t.airHumidityLow;
    _airHigh = t.airHumidityHigh;
  }

  String _fmtUptime(int sec) {
    final d = sec ~/ 86400;
    final h = (sec % 86400) ~/ 3600;
    return '$d ngày $h giờ';
  }

  @override
  Widget build(BuildContext context) {
    final dev = widget.snapshot.device;

    return ListView(
      padding: const EdgeInsets.fromLTRB(16, 12, 16, 28),
      children: [
        // Ngưỡng điều khiển
        Card(
          color: const Color(0xFFF1F5EB),
          elevation: 0,
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(18)),
          child: Padding(
            padding: const EdgeInsets.all(16),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                const Text('Ngưỡng điều khiển', style: TextStyle(fontSize: 16, fontWeight: FontWeight.w700)),
                const SizedBox(height: 12),
                _slider('Nhiệt độ cao', _tempHigh, 22, 40, 36, '°C', 'Mặc định 30 °C · 22–40', (v) => setState(() => _tempHigh = v)),
                _slider('Nhiệt độ thấp', _tempLow, 5, 25, 40, '°C', 'Mặc định 18 °C · 5–25', (v) => setState(() => _tempLow = v)),
                _slider('Đất khô', _soilDry, 30, 80, 50, '%', 'Mặc định 55 % · 30–80', (v) => setState(() => _soilDry = v)),
                _slider('Đất ướt', _soilWet, 60, 100, 40, '%', 'Mặc định 72 % · 60–100', (v) => setState(() => _soilWet = v)),
                _slider('Độ ẩm KK thấp', _airLow, 30, 85, 55, '%', 'Mặc định 65 % · 30–85 · thấp hơn: phun sương', (v) => setState(() => _airLow = v)),
                _slider('Độ ẩm KK cao', _airHigh, 50, 98, 48, '%', 'Mặc định 75 % · 50–98 · cao hơn: quạt + cửa sổ', (v) => setState(() => _airHigh = v)),
                const SizedBox(height: 10),
                Row(
                  children: [
                    Expanded(
                      child: OutlinedButton(
                        onPressed: () async {
                          await widget.onResetThresholds();
                          if (mounted) {
                            setState(() {
                              _tempHigh = 30;
                              _tempLow = 18;
                              _soilDry = 55;
                              _soilWet = 72;
                              _airLow = 65;
                              _airHigh = 75;
                            });
                          }
                        },
                        child: const Text('Mặc định'),
                      ),
                    ),
                    const SizedBox(width: 10),
                    Expanded(
                      child: FilledButton(
                        onPressed: () => widget.onSaveThresholds(ThresholdConfig(
                          tempHigh: _tempHigh,
                          tempLow: _tempLow,
                          soilDry: _soilDry,
                          soilWet: _soilWet,
                          airHumidityLow: _airLow,
                          airHumidityHigh: _airHigh,
                        )),
                        child: const Text('Lưu'),
                      ),
                    ),
                  ],
                ),
              ],
            ),
          ),
        ),
        const SizedBox(height: 14),

        // Máy chủ Spring Boot
        Card(
          color: const Color(0xFFF1F5EB),
          elevation: 0,
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(18)),
          child: Padding(
            padding: const EdgeInsets.all(16),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                const Text('Máy chủ Spring Boot', style: TextStyle(fontSize: 16, fontWeight: FontWeight.w700)),
                const SizedBox(height: 8),
                TextField(
                  controller: _serverCtrl,
                  decoration: const InputDecoration(
                    labelText: 'URL API (vd: http://192.168.100.202:8080/api/v1)',
                    border: OutlineInputBorder(),
                    isDense: true,
                  ),
                ),
                const SizedBox(height: 10),
                Align(
                  alignment: Alignment.centerRight,
                  child: FilledButton(
                    onPressed: () => widget.onChangeServerUrl(_serverCtrl.text),
                    child: const Text('Lưu & Kết nối'),
                  ),
                ),
              ],
            ),
          ),
        ),
        const SizedBox(height: 14),

        // Thiết bị ESP32
        Card(
          color: const Color(0xFFF1F5EB),
          elevation: 0,
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(18)),
          child: Padding(
            padding: const EdgeInsets.all(16),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                const Text('Thiết bị ESP32', style: TextStyle(fontSize: 16, fontWeight: FontWeight.w700)),
                const SizedBox(height: 10),
                _kv(
                  'Nguồn dữ liệu',
                  widget.snapshot.esp32HardwareConnected
                      ? 'ESP32 thật (đang kết nối)'
                      : (widget.snapshot.simulatorEnabled ? 'Đang chạy giả lập' : 'Chờ ESP32 thật'),
                ),
                _kv('Tên mạng', dev.hostname),
                _kv('Địa chỉ IP', dev.ipAddress),
                _kv('WiFi', '${dev.wifiRssi} dBm · Tốt'),
                _kv('Hoạt động', _fmtUptime(dev.uptimeSeconds)),
                _kv('Firmware', dev.firmwareVersion),
              ],
            ),
          ),
        ),
        const SizedBox(height: 14),

        // Thông báo & Giả lập
        Card(
          color: const Color(0xFFF1F5EB),
          elevation: 0,
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(18)),
          child: Column(
            children: [
              SwitchListTile(
                title: const Text('Thông báo đẩy', style: TextStyle(fontWeight: FontWeight.w700)),
                subtitle: const Text('Cảnh báo vượt ngưỡng và bệnh lá'),
                value: dev.pushNotificationsEnabled,
                onChanged: widget.onTogglePush,
              ),
              const Divider(height: 1, indent: 16, endIndent: 16),
              SwitchListTile(
                title: const Text('Giả lập cảm biến ESP32', style: TextStyle(fontWeight: FontWeight.w700)),
                subtitle: const Text('Tắt khi kết nối mạch ESP32 thật'),
                value: widget.snapshot.simulatorEnabled,
                onChanged: widget.onToggleSimulator,
              ),
            ],
          ),
        ),
        const SizedBox(height: 14),

        // Dành cho buổi demo
        Card(
          color: const Color(0xFFF1F5EB),
          elevation: 0,
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(18)),
          child: Padding(
            padding: const EdgeInsets.all(16),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                const Text('Kiểm tra kết nối', style: TextStyle(fontSize: 16, fontWeight: FontWeight.w700)),
                const SizedBox(height: 12),
                SizedBox(
                  width: double.infinity,
                  child: OutlinedButton.icon(
                    onPressed: widget.onToggleConnection,
                    icon: Icon(dev.online ? Icons.wifi_off : Icons.wifi),
                    label: Text(dev.online ? 'Giả lập ngắt kết nối' : 'Kết nối lại'),
                  ),
                ),
              ],
            ),
          ),
        ),
      ],
    );
  }

  Widget _slider(
    String label,
    double val,
    double min,
    double max,
    int divisions,
    String unit,
    String hint,
    ValueChanged<double> onChanged,
  ) {
    final valStr = unit == '°C' ? val.toStringAsFixed(1).replaceAll('.', ',') : val.toStringAsFixed(0);
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Text(label, style: const TextStyle(fontWeight: FontWeight.w600)),
            Text('$valStr $unit', style: const TextStyle(fontWeight: FontWeight.w800, color: Color(0xFF2B6A2E))),
          ],
        ),
        Slider(value: val.clamp(min, max), min: min, max: max, divisions: divisions, onChanged: onChanged),
        Text(hint, style: const TextStyle(fontSize: 11.5, color: Colors.black54)),
        const SizedBox(height: 10),
      ],
    );
  }

  Widget _kv(String k, String v) => Padding(
        padding: const EdgeInsets.symmetric(vertical: 5),
        child: Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Text(k, style: const TextStyle(color: Colors.black54)),
            Text(v, style: const TextStyle(fontWeight: FontWeight.w600)),
          ],
        ),
      );
}

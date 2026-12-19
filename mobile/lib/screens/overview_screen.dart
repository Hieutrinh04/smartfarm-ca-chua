import 'package:flutter/material.dart';
import '../models/dashboard_snapshot.dart';

class OverviewScreen extends StatelessWidget {
  final DashboardSnapshot snapshot;
  final ValueChanged<String> onModeChanged;

  const OverviewScreen({
    super.key,
    required this.snapshot,
    required this.onModeChanged,
  });

  String _relTime(DateTime dt) {
    final diff = DateTime.now().difference(dt).inSeconds;
    if (diff < 5) return 'vừa xong';
    if (diff < 60) return '$diff giây trước';
    if (diff < 3600) return '${diff ~/ 60} phút trước';
    return '${diff ~/ 3600} giờ trước';
  }

  String _fmt(double v, int digits) => v.toStringAsFixed(digits).replaceAll('.', ',');

  @override
  Widget build(BuildContext context) {
    final dev = snapshot.device;
    final act = snapshot.actuators;
    final r = snapshot.latestReading;
    final cfg = snapshot.thresholds;
    final leaf = snapshot.latestLeafDiagnosis;

    return ListView(
      padding: const EdgeInsets.fromLTRB(16, 12, 16, 92),
      children: [
        // Hero Mint-Green Status Card (#acf4a4)
        Container(
          padding: const EdgeInsets.all(16),
          decoration: BoxDecoration(
            color: const Color(0xFFACF4A4),
            borderRadius: BorderRadius.circular(20),
          ),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Row(
                children: [
                  Container(
                    width: 10,
                    height: 10,
                    decoration: BoxDecoration(
                      color: dev.online ? const Color(0xFF1B5E20) : const Color(0xFFBA1A1A),
                      shape: BoxShape.circle,
                    ),
                  ),
                  const SizedBox(width: 8),
                  Expanded(
                    child: Text(
                      dev.online
                          ? 'Trực tuyến · ${_relTime(dev.lastSeenAt)}'
                          : 'Mất kết nối ESP32',
                      style: const TextStyle(
                        color: Color(0xFF002204),
                        fontWeight: FontWeight.w600,
                        fontSize: 13,
                      ),
                    ),
                  ),
                  Text(
                    dev.isAuto ? 'Đang tự điều khiển' : 'Thủ công',
                    style: const TextStyle(
                      color: Color(0xFF002204),
                      fontSize: 12,
                      fontWeight: FontWeight.w500,
                    ),
                  ),
                ],
              ),
              const SizedBox(height: 12),
              SizedBox(
                width: double.infinity,
                child: SegmentedButton<String>(
                  segments: const [
                    ButtonSegment(value: 'MANUAL', label: Text('Thủ công')),
                    ButtonSegment(value: 'AUTO', label: Text('Tự động')),
                  ],
                  selected: {dev.isAuto ? 'AUTO' : 'MANUAL'},
                  onSelectionChanged: (set) => onModeChanged(set.first),
                ),
              ),
              const SizedBox(height: 12),
              Wrap(
                spacing: 8,
                runSpacing: 8,
                children: [
                  _DevicePill(label: 'Đèn', active: act.lampOn),
                  _DevicePill(label: 'Quạt', active: act.fanOn),
                  _DevicePill(label: 'Bơm', active: act.pumpOn),
                  _DevicePill(label: 'Phun sương', active: act.mistOn),
                  _DevicePill(label: 'Cửa sổ', active: act.windowOpen),
                ],
              ),
            ],
          ),
        ),
        const SizedBox(height: 14),

        // 3 Sensor Gauge Cards
        _SensorGaugeCard(
          title: 'NHIỆT ĐỘ (°C)',
          valueText: 'Hiện tại: ${_fmt(r.temperature, 1)}°C',
          value: r.temperature,
          min: 10,
          max: 40,
          low: cfg.tempLow,
          high: cfg.tempHigh,
          minLabel: '10°C',
          maxLabel: '40°C',
          lowLabel: 'Lạnh',
          highLabel: 'Nóng',
          gradient: const [Color(0xFF3B82F6), Color(0xFF22C55E), Color(0xFFF59E0B), Color(0xFFEF4444)],
        ),
        const SizedBox(height: 12),
        _SensorGaugeCard(
          title: 'ĐỘ ẨM KK (%)',
          valueText: 'Hiện tại: ${_fmt(r.airHumidity, 0)}%',
          value: r.airHumidity,
          min: 0,
          max: 100,
          low: cfg.airHumidityLow,
          high: cfg.airHumidityHigh,
          minLabel: '0%',
          maxLabel: '100%',
          lowLabel: 'Khô',
          highLabel: 'Ẩm cao',
          gradient: const [Color(0xFFF59E0B), Color(0xFF22C55E), Color(0xFF3B82F6)],
        ),
        const SizedBox(height: 12),
        _SensorGaugeCard(
          title: 'ĐỘ ẨM ĐẤT (%)',
          valueText: r.soilMoisture < 0 ? 'Không xác định (mất cảm biến)' : 'Hiện tại: ${_fmt(r.soilMoisture, 0)}%',
          unknown: r.soilMoisture < 0,
          value: r.soilMoisture,
          min: 10,
          max: 100,
          low: cfg.soilDry,
          high: cfg.soilWet,
          minLabel: '10%',
          maxLabel: '100%',
          lowLabel: 'Đất khô',
          highLabel: 'Đất ướt',
          gradient: const [Color(0xFFD97706), Color(0xFF22C55E), Color(0xFF0284C7)],
        ),
        const SizedBox(height: 14),

        // AI Leaf Inspection Card
        Card(
          color: const Color(0xFFF1F5EB),
          elevation: 0,
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(18)),
          child: Padding(
            padding: const EdgeInsets.all(16),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Row(
                  children: [
                    const Icon(Icons.eco_outlined, size: 18, color: Color(0xFF2B6A2E)),
                    const SizedBox(width: 6),
                    Text(
                      'AI kiểm tra lá · ${_relTime(leaf.capturedAt)}',
                      style: const TextStyle(fontSize: 12.5, fontWeight: FontWeight.w600, color: Color(0xFF435344)),
                    ),
                  ],
                ),
                const SizedBox(height: 8),
                Container(
                  padding: const EdgeInsets.symmetric(horizontal: 10, vertical: 4),
                  decoration: BoxDecoration(
                    color: leaf.healthy ? const Color(0xFFACF4A4) : const Color(0xFFFFDAD6),
                    borderRadius: BorderRadius.circular(999),
                  ),
                  child: Text(
                    '${leaf.diseaseName} · ${leaf.confidence}% (${leaf.bedLocation})',
                    style: TextStyle(
                      fontWeight: FontWeight.w700,
                      fontSize: 13,
                      color: leaf.healthy ? const Color(0xFF002204) : const Color(0xFFBA1A1A),
                    ),
                  ),
                ),
                const SizedBox(height: 8),
                Text(
                  leaf.recommendation,
                  style: const TextStyle(fontSize: 13, color: Color(0xFF2D382E)),
                ),
              ],
            ),
          ),
        ),
        const SizedBox(height: 12),

        // Latest Device Notification Card
        Card(
          color: const Color(0xFFF1F5EB),
          elevation: 0,
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(18)),
          child: Padding(
            padding: const EdgeInsets.all(16),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(
                  'Thông báo từ thiết bị · ${_relTime(dev.latestMessageAt)}',
                  style: const TextStyle(fontSize: 12.5, fontWeight: FontWeight.w600, color: Color(0xFF435344)),
                ),
                const SizedBox(height: 6),
                Text(
                  dev.latestMessage,
                  style: const TextStyle(fontSize: 14, fontWeight: FontWeight.w500),
                ),
              ],
            ),
          ),
        ),
      ],
    );
  }
}

class _DevicePill extends StatelessWidget {
  final String label;
  final bool active;
  const _DevicePill({required this.label, required this.active});

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
      decoration: BoxDecoration(
        color: active ? const Color(0xFF2B6A2E) : Colors.white.withValues(alpha: 0.72),
        borderRadius: BorderRadius.circular(999),
      ),
      child: Text(
        label,
        style: TextStyle(
          fontSize: 12,
          fontWeight: FontWeight.w700,
          color: active ? Colors.white : const Color(0xFF2A3B2B),
        ),
      ),
    );
  }
}

class _SensorGaugeCard extends StatelessWidget {
  final String title;
  final String valueText;
  final double value;
  final double min;
  final double max;
  final double low;
  final double high;
  final String minLabel;
  final String maxLabel;
  final String lowLabel;
  final String highLabel;
  final List<Color> gradient;
  final bool unknown; // cảm biến mất tín hiệu

  const _SensorGaugeCard({
    this.unknown = false,
    required this.title,
    required this.valueText,
    required this.value,
    required this.min,
    required this.max,
    required this.low,
    required this.high,
    required this.minLabel,
    required this.maxLabel,
    required this.lowLabel,
    required this.highLabel,
    required this.gradient,
  });

  @override
  Widget build(BuildContext context) {
    final isHigh = unknown || value > high;
    final isLow = !unknown && value < low;
    final statusText = unknown ? 'Mất cảm biến' : (isHigh ? highLabel : (isLow ? lowLabel : 'Bình thường'));
    final chipBg = isHigh
        ? const Color(0xFFFFDAD6)
        : (isLow ? const Color(0xFFFFE08A) : const Color(0xFFD4E8CF));
    final chipFg = isHigh
        ? const Color(0xFFBA1A1A)
        : (isLow ? const Color(0xFF7A4F00) : const Color(0xFF1B5E20));

    final frac = ((value - min) / (max - min)).clamp(0.0, 1.0);
    final lowFrac = ((low - min) / (max - min)).clamp(0.0, 1.0);
    final highFrac = ((high - min) / (max - min)).clamp(0.0, 1.0);

    return Card(
      color: const Color(0xFFF1F5EB),
      elevation: 0,
      shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(18)),
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Text(title, style: const TextStyle(fontSize: 12, fontWeight: FontWeight.w700, color: Color(0xFF435344))),
                Container(
                  padding: const EdgeInsets.symmetric(horizontal: 10, vertical: 3),
                  decoration: BoxDecoration(color: chipBg, borderRadius: BorderRadius.circular(999)),
                  child: Text(statusText, style: TextStyle(fontSize: 11.5, fontWeight: FontWeight.w700, color: chipFg)),
                ),
              ],
            ),
            const SizedBox(height: 6),
            Text(valueText, style: const TextStyle(fontSize: 18, fontWeight: FontWeight.w800)),
            const SizedBox(height: 12),
            LayoutBuilder(
              builder: (context, constraints) {
                final w = constraints.maxWidth;
                return SizedBox(
                  height: 24,
                  child: Stack(
                    alignment: Alignment.centerLeft,
                    children: [
                      Container(
                        height: 9,
                        decoration: BoxDecoration(
                          borderRadius: BorderRadius.circular(999),
                          gradient: LinearGradient(colors: gradient),
                        ),
                      ),
                      Positioned(
                        left: lowFrac * w,
                        child: Container(width: 2, height: 15, color: Colors.black54),
                      ),
                      Positioned(
                        left: highFrac * w,
                        child: Container(width: 2, height: 15, color: Colors.black54),
                      ),
                      Positioned(
                        left: (frac * w - 9).clamp(0.0, w - 18),
                        child: Container(
                          width: 18,
                          height: 18,
                          decoration: BoxDecoration(
                            color: const Color(0xFFD33A23),
                            shape: BoxShape.circle,
                            border: Border.all(color: Colors.white, width: 2.5),
                            boxShadow: const [BoxShadow(color: Colors.black26, blurRadius: 4)],
                          ),
                        ),
                      ),
                    ],
                  ),
                );
              },
            ),
            const SizedBox(height: 4),
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Text(minLabel, style: const TextStyle(fontSize: 11, color: Colors.black54)),
                Text('Ngưỡng: ${low.toStringAsFixed(0)} – ${high.toStringAsFixed(0)}',
                    style: const TextStyle(fontSize: 11, color: Colors.black54)),
                Text(maxLabel, style: const TextStyle(fontSize: 11, color: Colors.black54)),
              ],
            ),
          ],
        ),
      ),
    );
  }
}

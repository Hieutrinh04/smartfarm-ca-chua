import 'dart:math';
import 'package:flutter/material.dart';
import '../models/sensor_reading.dart';
import '../models/threshold_config.dart';

class ChartsScreen extends StatefulWidget {
  final ThresholdConfig thresholds;
  final Future<List<SensorReading>> Function(String range) onLoadCharts;

  const ChartsScreen({
    super.key,
    required this.thresholds,
    required this.onLoadCharts,
  });

  @override
  State<ChartsScreen> createState() => _ChartsScreenState();
}

class _ChartsScreenState extends State<ChartsScreen> {
  String _range = '1h';
  List<SensorReading> _points = [];
  bool _loading = true;

  @override
  void initState() {
    super.initState();
    _load();
  }

  Future<void> _load() async {
    setState(() => _loading = true);
    try {
      final pts = await widget.onLoadCharts(_range);
      if (mounted) setState(() => _points = pts);
    } finally {
      if (mounted) setState(() => _loading = false);
    }
  }

  @override
  Widget build(BuildContext context) {
    final cfg = widget.thresholds;
    return ListView(
      padding: const EdgeInsets.fromLTRB(16, 12, 16, 24),
      children: [
        SegmentedButton<String>(
          segments: const [
            ButtonSegment(value: '1h', label: Text('1 giờ')),
            ButtonSegment(value: '24h', label: Text('24 giờ')),
            ButtonSegment(value: '7d', label: Text('7 ngày')),
          ],
          selected: {_range},
          onSelectionChanged: (s) {
            _range = s.first;
            _load();
          },
        ),
        const SizedBox(height: 14),
        if (_loading)
          const Center(child: Padding(padding: EdgeInsets.all(32), child: CircularProgressIndicator()))
        else ...[
          _LineChartCard(
            title: 'Nhiệt độ',
            unit: '°C',
            values: _points.map((e) => e.temperature).toList(),
            minY: 10,
            maxY: 40,
            lowT: cfg.tempLow,
            highT: cfg.tempHigh,
            color: const Color(0xFFD33A23),
          ),
          const SizedBox(height: 12),
          _LineChartCard(
            title: 'Độ ẩm KK',
            unit: '%',
            values: _points.map((e) => e.airHumidity).toList(),
            minY: 0,
            maxY: 100,
            lowT: cfg.airHumidityLow,
            highT: cfg.airHumidityHigh,
            color: const Color(0xFF0284C7),
          ),
          const SizedBox(height: 12),
          _LineChartCard(
            title: 'Độ ẩm đất',
            unit: '%',
            values: _points.map((e) => e.soilMoisture).where((v) => v >= 0).toList(),
            minY: 10,
            maxY: 100,
            lowT: cfg.soilDry,
            highT: cfg.soilWet,
            color: const Color(0xFF2B6A2E),
          ),
        ],
      ],
    );
  }
}

class _LineChartCard extends StatelessWidget {
  final String title;
  final String unit;
  final List<double> values;
  final double minY;
  final double maxY;
  final double lowT;
  final double highT;
  final Color color;

  const _LineChartCard({
    required this.title,
    required this.unit,
    required this.values,
    required this.minY,
    required this.maxY,
    required this.lowT,
    required this.highT,
    required this.color,
  });

  @override
  Widget build(BuildContext context) {
    final vMin = values.isEmpty ? 0.0 : values.reduce(min);
    final vMax = values.isEmpty ? 0.0 : values.reduce(max);
    final rangeStr = values.isEmpty
        ? 'Chưa có dữ liệu'
        : '${vMin.toStringAsFixed(1).replaceAll('.', ',')} – ${vMax.toStringAsFixed(1).replaceAll('.', ',')} $unit';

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
                Text(title, style: const TextStyle(fontWeight: FontWeight.w700, fontSize: 15)),
                Text(rangeStr, style: const TextStyle(fontSize: 12.5, fontWeight: FontWeight.w600, color: Colors.black54)),
              ],
            ),
            const SizedBox(height: 4),
            Text('Ngưỡng: ${lowT.toStringAsFixed(0)} / ${highT.toStringAsFixed(0)} $unit',
                style: const TextStyle(fontSize: 11.5, color: Colors.black54)),
            const SizedBox(height: 12),
            SizedBox(
              height: 150,
              width: double.infinity,
              child: CustomPaint(
                painter: _AreaChartPainter(
                  values: values,
                  minY: minY,
                  maxY: maxY,
                  lowT: lowT,
                  highT: highT,
                  color: color,
                ),
              ),
            ),
          ],
        ),
      ),
    );
  }
}

class _AreaChartPainter extends CustomPainter {
  final List<double> values;
  final double minY, maxY, lowT, highT;
  final Color color;

  _AreaChartPainter({
    required this.values,
    required this.minY,
    required this.maxY,
    required this.lowT,
    required this.highT,
    required this.color,
  });

  @override
  void paint(Canvas canvas, Size size) {
    double toY(double v) => size.height - ((v - minY) / (maxY - minY)).clamp(0.0, 1.0) * size.height;

    void drawDashed(double y) {
      final p = Paint()
        ..color = const Color(0xFFBA1A1A).withValues(alpha: 0.65)
        ..strokeWidth = 1.2;
      double x = 0;
      while (x < size.width) {
        canvas.drawLine(Offset(x, y), Offset(min(x + 6, size.width), y), p);
        x += 10;
      }
    }

    drawDashed(toY(highT));
    drawDashed(toY(lowT));

    if (values.isEmpty) return;

    final path = Path();
    final fill = Path();
    for (int i = 0; i < values.length; i++) {
      final x = values.length == 1 ? size.width / 2 : (i / (values.length - 1)) * size.width;
      final y = toY(values[i]);
      if (i == 0) {
        path.moveTo(x, y);
        fill.moveTo(x, size.height);
        fill.lineTo(x, y);
      } else {
        path.lineTo(x, y);
        fill.lineTo(x, y);
      }
    }
    fill.lineTo(size.width, size.height);
    fill.close();

    canvas.drawPath(fill, Paint()..color = color.withValues(alpha: 0.16));
    canvas.drawPath(
      path,
      Paint()
        ..color = color
        ..style = PaintingStyle.stroke
        ..strokeWidth = 2.4
        ..strokeCap = StrokeCap.round
        ..strokeJoin = StrokeJoin.round,
    );
  }

  @override
  bool shouldRepaint(covariant _AreaChartPainter old) => old.values != values || old.highT != highT || old.lowT != lowT;
}

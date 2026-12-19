import 'dart:async';
import 'package:flutter/material.dart';
import '../models/control_response.dart';
import '../models/dashboard_snapshot.dart';

class ControlScreen extends StatefulWidget {
  final DashboardSnapshot snapshot;
  final Future<ControlResponse> Function(String system, bool on, bool confirmed) onToggleSystem;
  final Future<void> Function() onStopAll;
  final Future<void> Function(String mode) onModeChanged;

  const ControlScreen({
    super.key,
    required this.snapshot,
    required this.onToggleSystem,
    required this.onStopAll,
    required this.onModeChanged,
  });

  @override
  State<ControlScreen> createState() => _ControlScreenState();
}

class _ControlScreenState extends State<ControlScreen> {
  String? _pendingSystem;
  bool? _pendingOn;
  String? _warningText;
  Timer? _warnTimer;

  @override
  void dispose() {
    _warnTimer?.cancel();
    super.dispose();
  }

  Future<void> _handleToggle(String system, bool on) async {
    final isConfirmed = _pendingSystem == system && _pendingOn == on;
    final res = await widget.onToggleSystem(system, on, isConfirmed);

    if (!mounted) return;
    if (res.requiresConfirmation) {
      setState(() {
        _pendingSystem = system;
        _pendingOn = on;
        _warningText = res.warningMessage;
      });
      _warnTimer?.cancel();
      _warnTimer = Timer(const Duration(seconds: 10), () {
        if (mounted) {
          setState(() {
            _pendingSystem = null;
            _pendingOn = null;
            _warningText = null;
          });
        }
      });
    } else {
      _warnTimer?.cancel();
      setState(() {
        _pendingSystem = null;
        _pendingOn = null;
        _warningText = null;
      });
    }
  }

  Future<void> _showStopAllSheet() async {
    final confirmed = await showModalBottomSheet<bool>(
      context: context,
      showDragHandle: true,
      builder: (ctx) => Padding(
        padding: const EdgeInsets.fromLTRB(20, 4, 20, 24),
        child: Column(
          mainAxisSize: MainAxisSize.min,
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text('Tắt tất cả hệ thống?', style: TextStyle(fontSize: 18, fontWeight: FontWeight.w700)),
            const SizedBox(height: 8),
            const Text(
              'Đèn sưởi, quạt, bơm nước và phun sương sẽ dừng ngay lập tức và chuyển về chế độ Thủ công.',
              style: TextStyle(fontSize: 14, color: Colors.black54),
            ),
            const SizedBox(height: 20),
            Row(
              children: [
                Expanded(
                  child: OutlinedButton(
                    onPressed: () => Navigator.pop(ctx, false),
                    child: const Text('Huỷ'),
                  ),
                ),
                const SizedBox(width: 12),
                Expanded(
                  child: FilledButton(
                    style: FilledButton.styleFrom(backgroundColor: const Color(0xFFBA1A1A)),
                    onPressed: () => Navigator.pop(ctx, true),
                    child: const Text('Tắt tất cả'),
                  ),
                ),
              ],
            ),
          ],
        ),
      ),
    );
    if (confirmed == true) {
      await widget.onStopAll();
    }
  }

  @override
  Widget build(BuildContext context) {
    final isAuto = widget.snapshot.device.isAuto;
    final act = widget.snapshot.actuators;

    return ListView(
      padding: const EdgeInsets.fromLTRB(16, 12, 16, 24),
      children: [
        if (isAuto)
          Container(
            padding: const EdgeInsets.all(14),
            margin: const EdgeInsets.only(bottom: 14),
            decoration: BoxDecoration(
              color: const Color(0xFFBCEBEE),
              borderRadius: BorderRadius.circular(14),
            ),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                const Row(
                  children: [
                    Icon(Icons.info_outline, color: Color(0xFF004F54)),
                    SizedBox(width: 10),
                    Expanded(
                      child: Text(
                        'Chế độ Tự động đang điều khiển theo ngưỡng. Chuyển sang Thủ công để tự bật tắt.',
                        style: TextStyle(fontSize: 13, color: Color(0xFF002022)),
                      ),
                    ),
                  ],
                ),
                const SizedBox(height: 10),
                Align(
                  alignment: Alignment.centerRight,
                  child: FilledButton.tonal(
                    onPressed: () => widget.onModeChanged('MANUAL'),
                    child: const Text('Chuyển sang Thủ công'),
                  ),
                ),
              ],
            ),
          ),

        if (_warningText != null)
          Container(
            padding: const EdgeInsets.all(14),
            margin: const EdgeInsets.only(bottom: 14),
            decoration: BoxDecoration(
              color: const Color(0xFFFFE08A),
              borderRadius: BorderRadius.circular(14),
            ),
            child: Row(
              children: [
                const Icon(Icons.warning_amber_rounded, color: Color(0xFF7A4F00)),
                const SizedBox(width: 10),
                Expanded(
                  child: Text(
                    _warningText!,
                    style: const TextStyle(fontSize: 13, fontWeight: FontWeight.w600, color: Color(0xFF422C00)),
                  ),
                ),
              ],
            ),
          ),

        _SystemTile(
          title: 'Làm ấm',
          subtitle: 'Đèn sưởi${act.heatingOn ? ' · đang chạy' : ''}',
          icon: Icons.wb_sunny_outlined,
          value: act.heatingOn,
          disabled: isAuto,
          highlighted: _pendingSystem == 'heating',
          onChanged: (v) => _handleToggle('heating', v),
        ),
        _SystemTile(
          title: 'Làm mát',
          subtitle: 'Quạt + phun sương${act.coolingOn ? ' · đang chạy' : ''}',
          icon: Icons.ac_unit_rounded,
          value: act.coolingOn,
          disabled: isAuto,
          highlighted: _pendingSystem == 'cooling',
          onChanged: (v) => _handleToggle('cooling', v),
        ),
        _SystemTile(
          title: 'Tưới',
          subtitle: 'Máy bơm nước${act.wateringOn ? ' · đang chạy' : ''}',
          icon: Icons.water_drop_outlined,
          value: act.wateringOn,
          disabled: isAuto,
          highlighted: _pendingSystem == 'watering',
          onChanged: (v) => _handleToggle('watering', v),
        ),
        _SystemTile(
          title: 'Làm khô đất',
          subtitle: 'Quạt thông gió + Cửa sổ SG90${act.soilDryingOn ? ' · đang chạy' : ''}',
          icon: Icons.air_rounded,
          value: act.soilDryingOn,
          disabled: isAuto,
          highlighted: _pendingSystem == 'soilDrying',
          onChanged: (v) => _handleToggle('soilDrying', v),
        ),
        _SystemTile(
          title: 'Tạo ẩm',
          subtitle: 'Phun sương khi độ ẩm KK thấp${act.humidifyingOn ? ' · đang chạy' : ''}',
          icon: Icons.cloud_outlined,
          value: act.humidifyingOn,
          disabled: isAuto,
          highlighted: _pendingSystem == 'humidifying',
          onChanged: (v) => _handleToggle('humidifying', v),
        ),
        _SystemTile(
          title: 'Thông gió giảm ẩm',
          subtitle: 'Quạt + Cửa sổ khi độ ẩm KK cao${act.ventilatingOn ? ' · đang chạy' : ''}',
          icon: Icons.wind_power_outlined,
          value: act.ventilatingOn,
          disabled: isAuto,
          highlighted: _pendingSystem == 'ventilating',
          onChanged: (v) => _handleToggle('ventilating', v),
        ),

        const SizedBox(height: 12),
        Card(
          color: const Color(0xFFF1F5EB),
          elevation: 0,
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(18)),
          child: Padding(
            padding: const EdgeInsets.all(16),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                const Text('Thiết bị đang chạy', style: TextStyle(fontWeight: FontWeight.w700, fontSize: 14)),
                const SizedBox(height: 10),
                Wrap(
                  spacing: 8,
                  runSpacing: 8,
                  children: [
                    _HwStatusChip('Đèn', act.lampOn),
                    _HwStatusChip('Quạt', act.fanOn),
                    _HwStatusChip('Bơm', act.pumpOn),
                    _HwStatusChip('Phun sương', act.mistOn),
                    _HwStatusChip('Cửa sổ', act.windowOpen),
                  ],
                ),
              ],
            ),
          ),
        ),

        const SizedBox(height: 18),
        SizedBox(
          width: double.infinity,
          height: 48,
          child: FilledButton.tonal(
            style: FilledButton.styleFrom(
              backgroundColor: const Color(0xFFFFDAD6),
              foregroundColor: const Color(0xFFBA1A1A),
              shape: const StadiumBorder(),
            ),
            onPressed: _showStopAllSheet,
            child: const Text('Tắt tất cả', style: TextStyle(fontWeight: FontWeight.w700, fontSize: 15)),
          ),
        ),
      ],
    );
  }
}

class _SystemTile extends StatelessWidget {
  final String title;
  final String subtitle;
  final IconData icon;
  final bool value;
  final bool disabled;
  final bool highlighted;
  final ValueChanged<bool> onChanged;

  const _SystemTile({
    required this.title,
    required this.subtitle,
    required this.icon,
    required this.value,
    required this.disabled,
    required this.highlighted,
    required this.onChanged,
  });

  @override
  Widget build(BuildContext context) {
    return Card(
      color: highlighted ? const Color(0xFFFFE08A) : const Color(0xFFF1F5EB),
      elevation: 0,
      margin: const EdgeInsets.only(bottom: 10),
      shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(16)),
      child: SwitchListTile(
        secondary: Icon(icon, color: const Color(0xFF2B6A2E)),
        title: Text(title, style: const TextStyle(fontWeight: FontWeight.w700)),
        subtitle: Text(subtitle),
        value: value,
        onChanged: disabled ? null : onChanged,
      ),
    );
  }
}

class _HwStatusChip extends StatelessWidget {
  final String label;
  final bool on;
  const _HwStatusChip(this.label, this.on);

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
      decoration: BoxDecoration(
        color: on ? const Color(0xFF2B6A2E) : const Color(0xFFE0E4DA),
        borderRadius: BorderRadius.circular(999),
      ),
      child: Text(
        '$label: ${on ? 'chạy' : 'tắt'}',
        style: TextStyle(
          fontSize: 12,
          fontWeight: FontWeight.w700,
          color: on ? Colors.white : Colors.black54,
        ),
      ),
    );
  }
}

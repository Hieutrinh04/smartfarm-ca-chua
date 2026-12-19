import 'package:flutter/material.dart';
import '../models/alert_event.dart';

class AlertsScreen extends StatefulWidget {
  final List<AlertEvent> alerts;
  final Future<void> Function() onMarkAllRead;

  const AlertsScreen({
    super.key,
    required this.alerts,
    required this.onMarkAllRead,
  });

  @override
  State<AlertsScreen> createState() => _AlertsScreenState();
}

class _AlertsScreenState extends State<AlertsScreen> {
  String _category = 'ALL';

  String _fmtTime(DateTime d) {
    String p(int n) => n.toString().padLeft(2, '0');
    return '${p(d.hour)}:${p(d.minute)} ${p(d.day)}-${p(d.month)}';
  }

  @override
  Widget build(BuildContext context) {
    final filtered = _category == 'ALL'
        ? widget.alerts
        : widget.alerts.where((a) => a.category == _category).toList();

    return Column(
      children: [
        Padding(
          padding: const EdgeInsets.fromLTRB(16, 10, 16, 4),
          child: SingleChildScrollView(
            scrollDirection: Axis.horizontal,
            child: Row(
              children: [
                _chip('ALL', 'Tất cả'),
                const SizedBox(width: 8),
                _chip('THRESHOLD', 'Vượt ngưỡng'),
                const SizedBox(width: 8),
                _chip('WRONG_ACTION', 'Thao tác sai'),
                const SizedBox(width: 8),
                _chip('LEAF_DISEASE', 'Bệnh lá'),
              ],
            ),
          ),
        ),
        Align(
          alignment: Alignment.centerRight,
          child: Padding(
            padding: const EdgeInsets.symmetric(horizontal: 12),
            child: TextButton.icon(
              onPressed: widget.onMarkAllRead,
              icon: const Icon(Icons.done_all, size: 18),
              label: const Text('Đánh dấu đã đọc'),
            ),
          ),
        ),
        Expanded(
          child: filtered.isEmpty
              ? const Center(child: Text('Không có cảnh báo nào.'))
              : ListView.builder(
                  padding: const EdgeInsets.fromLTRB(16, 0, 16, 20),
                  itemCount: filtered.length,
                  itemBuilder: (_, idx) {
                    final a = filtered[idx];
                    final (bg, fg, ico) = switch (a.category) {
                      'THRESHOLD' => (const Color(0xFFFFDAD6), const Color(0xFFBA1A1A), Icons.thermostat),
                      'WRONG_ACTION' => (const Color(0xFFFFE08A), const Color(0xFF7A4F00), Icons.warning_amber_rounded),
                      _ => (const Color(0xFFEFE9FF), const Color(0xFF6D3FD6), Icons.eco_outlined),
                    };

                    return Card(
                      color: const Color(0xFFF1F5EB),
                      elevation: 0,
                      margin: const EdgeInsets.only(bottom: 10),
                      shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(16)),
                      child: ListTile(
                        leading: CircleAvatar(backgroundColor: bg, foregroundColor: fg, child: Icon(ico, size: 20)),
                        title: Row(
                          children: [
                            if (!a.read)
                              Container(
                                width: 8,
                                height: 8,
                                margin: const EdgeInsets.only(right: 6),
                                decoration: const BoxDecoration(color: Color(0xFFBA1A1A), shape: BoxShape.circle),
                              ),
                            Expanded(
                              child: Text(a.title, style: const TextStyle(fontWeight: FontWeight.w700, fontSize: 14)),
                            ),
                          ],
                        ),
                        subtitle: Padding(
                          padding: const EdgeInsets.only(top: 4),
                          child: Column(
                            crossAxisAlignment: CrossAxisAlignment.start,
                            children: [
                              Text(a.description, style: const TextStyle(fontSize: 13)),
                              const SizedBox(height: 4),
                              Text(_fmtTime(a.createdAt), style: const TextStyle(fontSize: 11.5, color: Colors.black54)),
                            ],
                          ),
                        ),
                      ),
                    );
                  },
                ),
        ),
      ],
    );
  }

  Widget _chip(String key, String label) {
    return ChoiceChip(
      label: Text(label),
      selected: _category == key,
      onSelected: (_) => setState(() => _category = key),
    );
  }
}

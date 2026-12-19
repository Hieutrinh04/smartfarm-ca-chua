class AlertEvent {
  final int id;
  final String category; // THRESHOLD | WRONG_ACTION | LEAF_DISEASE
  final String severity;
  final String title;
  final String description;
  final bool read;
  final DateTime createdAt;

  AlertEvent({
    required this.id,
    required this.category,
    required this.severity,
    required this.title,
    required this.description,
    required this.read,
    required this.createdAt,
  });

  factory AlertEvent.fromJson(Map<String, dynamic> j) => AlertEvent(
        id: (j['id'] as num?)?.toInt() ?? 0,
        category: j['category'] ?? 'THRESHOLD',
        severity: j['severity'] ?? 'WARNING',
        title: j['title'] ?? '',
        description: j['description'] ?? '',
        read: j['read'] ?? false,
        createdAt: DateTime.tryParse(j['createdAt'] ?? '') ?? DateTime.now(),
      );
}

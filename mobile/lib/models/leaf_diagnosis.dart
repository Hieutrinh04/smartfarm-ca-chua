class LeafDiagnosis {
  final String diseaseName;
  final int confidence;
  final String bedLocation;
  final String recommendation;
  final bool healthy;
  final DateTime capturedAt;

  LeafDiagnosis({
    required this.diseaseName,
    required this.confidence,
    required this.bedLocation,
    required this.recommendation,
    required this.healthy,
    required this.capturedAt,
  });

  factory LeafDiagnosis.fromJson(Map<String, dynamic> j) => LeafDiagnosis(
        diseaseName: j['diseaseName'] ?? 'Nhiễm nấm',
        confidence: (j['confidence'] as num?)?.toInt() ?? 87,
        bedLocation: j['bedLocation'] ?? 'Luống 3',
        recommendation: j['recommendation'] ?? '',
        healthy: j['healthy'] ?? false,
        capturedAt: DateTime.tryParse(j['capturedAt'] ?? '') ?? DateTime.now(),
      );
}

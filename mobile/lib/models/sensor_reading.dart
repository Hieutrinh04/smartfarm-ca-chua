class SensorReading {
  final double temperature;
  final double airHumidity;
  final double soilMoisture;
  final DateTime recordedAt;

  SensorReading({
    required this.temperature,
    required this.airHumidity,
    required this.soilMoisture,
    required this.recordedAt,
  });

  factory SensorReading.fromJson(Map<String, dynamic> j) => SensorReading(
        temperature: (j['temperature'] as num?)?.toDouble() ?? 29.5,
        airHumidity: (j['airHumidity'] as num?)?.toDouble() ?? 74.0,
        soilMoisture: (j['soilMoisture'] as num?)?.toDouble() ?? 66.0,
        recordedAt: DateTime.tryParse(j['recordedAt'] ?? '') ?? DateTime.now(),
      );
}

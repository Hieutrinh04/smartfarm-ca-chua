class ThresholdConfig {
  final double tempHigh;
  final double tempLow;
  final double soilDry;
  final double soilWet;
  final double airHumidityLow;
  final double airHumidityHigh;

  ThresholdConfig({
    required this.tempHigh,
    required this.tempLow,
    required this.soilDry,
    required this.soilWet,
    required this.airHumidityLow,
    required this.airHumidityHigh,
  });

  factory ThresholdConfig.defaults() => ThresholdConfig(
        tempHigh: 30.0,
        tempLow: 18.0,
        soilDry: 55.0,
        soilWet: 72.0,
        airHumidityLow: 65.0,
        airHumidityHigh: 75.0,
      );

  factory ThresholdConfig.fromJson(Map<String, dynamic> j) => ThresholdConfig(
        tempHigh: (j['tempHigh'] as num?)?.toDouble() ?? 30.0,
        tempLow: (j['tempLow'] as num?)?.toDouble() ?? 18.0,
        soilDry: (j['soilDry'] as num?)?.toDouble() ?? 55.0,
        soilWet: (j['soilWet'] as num?)?.toDouble() ?? 72.0,
        airHumidityLow: (j['airHumidityLow'] as num?)?.toDouble() ?? 65.0,
        airHumidityHigh: (j['airHumidityHigh'] as num?)?.toDouble() ?? 75.0,
      );

  Map<String, dynamic> toJson() => {
        'tempHigh': tempHigh,
        'tempLow': tempLow,
        'soilDry': soilDry,
        'soilWet': soilWet,
        'airHumidityLow': airHumidityLow,
        'airHumidityHigh': airHumidityHigh,
      };

  // So sánh theo giá trị: màn hình Cài đặt chỉ cập nhật lại thanh trượt khi ngưỡng thật sự đổi
  // (vd đổi từ Web / app Blynk), không reset khi đang kéo mỗi lần làm mới 2 giây.
  @override
  bool operator ==(Object other) =>
      other is ThresholdConfig &&
      other.tempHigh == tempHigh &&
      other.tempLow == tempLow &&
      other.soilDry == soilDry &&
      other.soilWet == soilWet &&
      other.airHumidityLow == airHumidityLow &&
      other.airHumidityHigh == airHumidityHigh;

  @override
  int get hashCode => Object.hash(tempHigh, tempLow, soilDry, soilWet, airHumidityLow, airHumidityHigh);
}

import 'actuator_state.dart';
import 'alert_event.dart';
import 'device_status.dart';
import 'leaf_diagnosis.dart';
import 'sensor_reading.dart';
import 'threshold_config.dart';

class DashboardSnapshot {
  final DeviceStatus device;
  final ThresholdConfig thresholds;
  final ActuatorState actuators;
  final SensorReading latestReading;
  final LeafDiagnosis latestLeafDiagnosis;
  final int unreadAlerts;
  final List<AlertEvent> alerts;
  final bool simulatorEnabled;
  final bool esp32HardwareConnected;

  DashboardSnapshot({
    required this.device,
    required this.thresholds,
    required this.actuators,
    required this.latestReading,
    required this.latestLeafDiagnosis,
    required this.unreadAlerts,
    required this.alerts,
    this.simulatorEnabled = true,
    this.esp32HardwareConnected = false,
  });

  factory DashboardSnapshot.fromJson(Map<String, dynamic> j) => DashboardSnapshot(
        device: DeviceStatus.fromJson(j['device'] ?? {}),
        thresholds: ThresholdConfig.fromJson(j['thresholds'] ?? {}),
        actuators: ActuatorState.fromJson(j['actuators'] ?? {}),
        latestReading: SensorReading.fromJson(j['latestReading'] ?? {}),
        latestLeafDiagnosis: LeafDiagnosis.fromJson(j['latestLeafDiagnosis'] ?? {}),
        unreadAlerts: (j['unreadAlerts'] as num?)?.toInt() ?? 0,
        alerts: (j['alerts'] as List<dynamic>? ?? [])
            .map((e) => AlertEvent.fromJson(e as Map<String, dynamic>))
            .toList(),
        simulatorEnabled: j['simulatorEnabled'] ?? true,
        esp32HardwareConnected: j['esp32HardwareConnected'] ?? false,
      );

  factory DashboardSnapshot.sample() => DashboardSnapshot(
        device: DeviceStatus(
          greenhouseName: 'Nhà kính cà chua',
          hostname: 'smartfarm-cachua.local',
          ipAddress: '192.168.1.50',
          wifiRssi: -58,
          uptimeSeconds: 277200,
          firmwareVersion: 'v2.1',
          online: true,
          controlMode: 'AUTO',
          pushNotificationsEnabled: true,
          lastSeenAt: DateTime.now(),
          latestMessage: 'Tự động tắt hệ thống làm khô đất.',
          latestMessageAt: DateTime.now().subtract(const Duration(seconds: 15)),
        ),
        thresholds: ThresholdConfig.defaults(),
        actuators: ActuatorState(
          heatingOn: false,
          coolingOn: true,
          wateringOn: false,
          soilDryingOn: false,
          lampOn: false,
          fanOn: true,
          pumpOn: false,
          mistOn: true,
        ),
        latestReading: SensorReading(
          temperature: 30.2,
          airHumidity: 74,
          soilMoisture: 66,
          recordedAt: DateTime.now(),
        ),
        latestLeafDiagnosis: LeafDiagnosis(
          diseaseName: 'Nhiễm nấm',
          confidence: 87,
          bedLocation: 'Luống 3',
          recommendation:
              'Ngắt bỏ lá bệnh, giảm độ ẩm, tăng thông gió; phun thuốc gốc đồng hoặc Mancozeb theo nhãn.',
          healthy: false,
          capturedAt: DateTime.now().subtract(const Duration(minutes: 8)),
        ),
        unreadAlerts: 3,
        alerts: [
          AlertEvent(
            id: 1,
            category: 'THRESHOLD',
            severity: 'CRITICAL',
            title: 'Nhiệt độ vượt ngưỡng cao',
            description: 'Nhiệt độ đạt 30,2°C (ngưỡng 30°C). Đã tự động bật làm mát.',
            read: false,
            createdAt: DateTime.now().subtract(const Duration(minutes: 2)),
          ),
          AlertEvent(
            id: 2,
            category: 'LEAF_DISEASE',
            severity: 'WARNING',
            title: 'Phát hiện bệnh lá: Nhiễm nấm (87%)',
            description: 'Camera phát hiện nhiễm nấm ở luống 3.',
            read: false,
            createdAt: DateTime.now().subtract(const Duration(minutes: 8)),
          ),
          AlertEvent(
            id: 3,
            category: 'WRONG_ACTION',
            severity: 'WARNING',
            title: 'Thao tác sai: Tưới nước',
            description: 'Bật tưới khi độ ẩm đất đã ướt (88%).',
            read: false,
            createdAt: DateTime.now().subtract(const Duration(minutes: 40)),
          ),
        ],
      );
}

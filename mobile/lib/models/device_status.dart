class DeviceStatus {
  final String greenhouseName;
  final String hostname;
  final String ipAddress;
  final int wifiRssi;
  final int uptimeSeconds;
  final String firmwareVersion;
  final bool online;
  final String controlMode; // AUTO | MANUAL
  final bool pushNotificationsEnabled;
  final DateTime lastSeenAt;
  final String latestMessage;
  final DateTime latestMessageAt;

  DeviceStatus({
    required this.greenhouseName,
    required this.hostname,
    required this.ipAddress,
    required this.wifiRssi,
    required this.uptimeSeconds,
    required this.firmwareVersion,
    required this.online,
    required this.controlMode,
    required this.pushNotificationsEnabled,
    required this.lastSeenAt,
    required this.latestMessage,
    required this.latestMessageAt,
  });

  bool get isAuto => controlMode.toUpperCase() == 'AUTO';

  factory DeviceStatus.fromJson(Map<String, dynamic> j) => DeviceStatus(
        greenhouseName: j['greenhouseName'] ?? 'Nhà kính cà chua',
        hostname: j['hostname'] ?? 'smartfarm-cachua.local',
        ipAddress: j['ipAddress'] ?? '192.168.1.50',
        wifiRssi: (j['wifiRssi'] as num?)?.toInt() ?? -58,
        uptimeSeconds: (j['uptimeSeconds'] as num?)?.toInt() ?? 277200,
        firmwareVersion: j['firmwareVersion'] ?? 'v2.1',
        online: j['online'] ?? true,
        controlMode: j['controlMode'] ?? 'AUTO',
        pushNotificationsEnabled: j['pushNotificationsEnabled'] ?? true,
        lastSeenAt: DateTime.tryParse(j['lastSeenAt'] ?? '') ?? DateTime.now(),
        latestMessage: j['latestMessage'] ?? '',
        latestMessageAt: DateTime.tryParse(j['latestMessageAt'] ?? '') ?? DateTime.now(),
      );
}

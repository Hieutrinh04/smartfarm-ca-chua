import 'dart:convert';
import 'package:flutter/foundation.dart';
import 'package:http/http.dart' as http;
import '../models/control_response.dart';
import '../models/dashboard_snapshot.dart';
import '../models/leaf_diagnosis.dart';
import '../models/sensor_reading.dart';
import '../models/threshold_config.dart';

class SmartFarmApi {
  static String? _overrideBaseUrl;

  static String get baseUrl {
    if (_overrideBaseUrl != null && _overrideBaseUrl!.isNotEmpty) {
      return _overrideBaseUrl!;
    }
    const custom = String.fromEnvironment('API_BASE_URL', defaultValue: '');
    if (custom.isNotEmpty) return custom;
    if (kIsWeb) return 'http://localhost:8084/v1';
    if (defaultTargetPlatform == TargetPlatform.android) {
      return 'http://192.168.1.191:8080/api/v1';
    }
    return 'http://localhost:8080/api/v1';
  }

  static void setBaseUrl(String raw) {
    var u = raw.trim();
    if (u.isEmpty) return;
    if (!u.startsWith('http://') && !u.startsWith('https://')) {
      u = 'http://$u';
    }
    if (u.endsWith('/')) u = u.substring(0, u.length - 1);
    if (!u.endsWith('/api/v1')) {
      u = '$u/api/v1';
    }
    _overrideBaseUrl = u;
  }

  final http.Client _client = http.Client();
  static const _timeout = Duration(seconds: 4);

  Future<DashboardSnapshot> fetchDashboard() async {
    final res = await _client.get(Uri.parse('$baseUrl/dashboard')).timeout(_timeout);
    if (res.statusCode != 200) throw Exception('HTTP ${res.statusCode}');
    return DashboardSnapshot.fromJson(jsonDecode(utf8.decode(res.bodyBytes)));
  }

  Future<List<SensorReading>> fetchCharts(String range) async {
    final res = await _client.get(Uri.parse('$baseUrl/charts?range=$range')).timeout(_timeout);
    if (res.statusCode != 200) throw Exception('HTTP ${res.statusCode}');
    final list = jsonDecode(utf8.decode(res.bodyBytes)) as List<dynamic>;
    return list.map((e) => SensorReading.fromJson(e as Map<String, dynamic>)).toList();
  }

  Future<void> setMode(String mode) async {
    final res = await _client
        .post(
          Uri.parse('$baseUrl/mode'),
          headers: {'Content-Type': 'application/json'},
          body: jsonEncode({'mode': mode}),
        )
        .timeout(_timeout);
    if (res.statusCode < 200 || res.statusCode >= 300) throw Exception('HTTP ${res.statusCode}');
  }

  Future<ControlResponse> controlSystem(String system, bool on, {bool confirmed = false}) async {
    final res = await _client
        .post(
          Uri.parse('$baseUrl/control'),
          headers: {'Content-Type': 'application/json'},
          body: jsonEncode({'system': system, 'on': on, 'confirmed': confirmed}),
        )
        .timeout(_timeout);
    if (res.statusCode < 200 || res.statusCode >= 300) throw Exception('HTTP ${res.statusCode}');
    return ControlResponse.fromJson(jsonDecode(utf8.decode(res.bodyBytes)));
  }

  Future<void> stopAll() async {
    final res = await _client.post(Uri.parse('$baseUrl/control/stop-all')).timeout(_timeout);
    if (res.statusCode < 200 || res.statusCode >= 300) throw Exception('HTTP ${res.statusCode}');
  }

  Future<void> updateThresholds(ThresholdConfig cfg) async {
    final res = await _client
        .put(
          Uri.parse('$baseUrl/thresholds'),
          headers: {'Content-Type': 'application/json'},
          body: jsonEncode(cfg.toJson()),
        )
        .timeout(_timeout);
    if (res.statusCode < 200 || res.statusCode >= 300) throw Exception('HTTP ${res.statusCode}');
  }

  Future<void> resetThresholds() async {
    final res = await _client.post(Uri.parse('$baseUrl/thresholds/reset')).timeout(_timeout);
    if (res.statusCode < 200 || res.statusCode >= 300) throw Exception('HTTP ${res.statusCode}');
  }

  Future<void> markAllAlertsRead() async {
    final res = await _client.post(Uri.parse('$baseUrl/alerts/read-all')).timeout(_timeout);
    if (res.statusCode < 200 || res.statusCode >= 300) throw Exception('HTTP ${res.statusCode}');
  }

  Future<void> toggleNotifications(bool enabled) async {
    final res = await _client
        .post(
          Uri.parse('$baseUrl/settings/notifications'),
          headers: {'Content-Type': 'application/json'},
          body: jsonEncode({'enabled': enabled}),
        )
        .timeout(_timeout);
    if (res.statusCode < 200 || res.statusCode >= 300) throw Exception('HTTP ${res.statusCode}');
  }

  Future<LeafDiagnosis> captureLeaf() async {
    final res = await _client.post(Uri.parse('$baseUrl/demo/capture-leaf')).timeout(_timeout);
    if (res.statusCode < 200 || res.statusCode >= 300) throw Exception('HTTP ${res.statusCode}');
    return LeafDiagnosis.fromJson(jsonDecode(utf8.decode(res.bodyBytes)));
  }

  Future<void> toggleConnection() async {
    final res = await _client.post(Uri.parse('$baseUrl/demo/toggle-connection')).timeout(_timeout);
    if (res.statusCode < 200 || res.statusCode >= 300) throw Exception('HTTP ${res.statusCode}');
  }

  Future<void> toggleSimulator(bool enabled) async {
    final res = await _client
        .post(
          Uri.parse('$baseUrl/settings/simulator'),
          headers: {'Content-Type': 'application/json'},
          body: jsonEncode({'enabled': enabled}),
        )
        .timeout(_timeout);
    if (res.statusCode < 200 || res.statusCode >= 300) throw Exception('HTTP ${res.statusCode}');
  }
}

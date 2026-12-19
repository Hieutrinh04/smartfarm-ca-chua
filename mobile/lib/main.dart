import 'dart:async';
import 'package:flutter/material.dart';
import 'models/dashboard_snapshot.dart';
import 'services/smartfarm_api.dart';
import 'screens/overview_screen.dart';
import 'screens/control_screen.dart';
import 'screens/charts_screen.dart';
import 'screens/alerts_screen.dart';
import 'screens/settings_screen.dart';

void main() {
  runApp(const SmartFarmApp());
}

class SmartFarmApp extends StatelessWidget {
  const SmartFarmApp({super.key});

  @override
  Widget build(BuildContext context) {
    final scheme = ColorScheme.fromSeed(
      seedColor: const Color(0xFF2E7D32),
      surface: const Color(0xFFF7FBF1),
    );
    return MaterialApp(
      title: 'SmartFarm Cà Chua',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        useMaterial3: true,
        colorScheme: scheme,
        scaffoldBackgroundColor: const Color(0xFFF7FBF1),
        fontFamily: 'Roboto',
      ),
      home: const _SplashGate(),
    );
  }
}

class _SplashGate extends StatefulWidget {
  const _SplashGate();

  @override
  State<_SplashGate> createState() => _SplashGateState();
}

class _SplashGateState extends State<_SplashGate> {
  bool _ready = false;

  @override
  void initState() {
    super.initState();
    Future.delayed(const Duration(milliseconds: 900), () {
      if (mounted) setState(() => _ready = true);
    });
  }

  @override
  Widget build(BuildContext context) {
    if (_ready) return const MainShell();
    return const Scaffold(
      backgroundColor: Color(0xFF2B6A2E),
      body: Center(
        child: Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            CircleAvatar(
              radius: 38,
              backgroundColor: Colors.white24,
              child: Icon(Icons.eco_rounded, size: 42, color: Color(0xFFACF4A4)),
            ),
            SizedBox(height: 16),
            Text(
              'SmartFarm Cà Chua',
              style: TextStyle(color: Colors.white, fontSize: 22, fontWeight: FontWeight.w800),
            ),
            SizedBox(height: 6),
            Text(
              'Điều khiển nhà kính IoT',
              style: TextStyle(color: Colors.white70, fontSize: 13),
            ),
          ],
        ),
      ),
    );
  }
}

class MainShell extends StatefulWidget {
  const MainShell({super.key});

  @override
  State<MainShell> createState() => _MainShellState();
}

class _MainShellState extends State<MainShell> {
  final SmartFarmApi _api = SmartFarmApi();
  int _tab = 0;
  DashboardSnapshot _snapshot = DashboardSnapshot.sample();
  bool _connectedToServer = false;
  Timer? _pollTimer;

  static const _titles = [
    'Nhà kính cà chua',
    'Điều khiển',
    'Biểu đồ',
    'Cảnh báo',
    'Cài đặt',
  ];

  @override
  void initState() {
    super.initState();
    _refresh();
    _pollTimer = Timer.periodic(const Duration(seconds: 2), (_) => _refresh());
  }

  @override
  void dispose() {
    _pollTimer?.cancel();
    super.dispose();
  }

  Future<void> _refresh() async {
    try {
      final data = await _api.fetchDashboard();
      if (mounted) {
        setState(() {
          _snapshot = data;
          _connectedToServer = true;
        });
      }
    } catch (_) {
      if (mounted && _connectedToServer) {
        setState(() => _connectedToServer = false);
      }
    }
  }

  void _snack(String msg) {
    if (!mounted) return;
    ScaffoldMessenger.of(context)
      ..hideCurrentSnackBar()
      ..showSnackBar(SnackBar(content: Text(msg), behavior: SnackBarBehavior.floating));
  }

  Future<void> _setMode(String mode) async {
    try {
      await _api.setMode(mode);
      _snack(mode == 'AUTO' ? 'Chế độ Tự động' : 'Chế độ Thủ công');
      await _refresh();
    } catch (_) {
      _snack('Chưa kết nối backend Spring Boot');
    }
  }

  Future<void> _captureLeaf() async {
    try {
      final diag = await _api.captureLeaf();
      _snack('AI lá (${diag.bedLocation}): ${diag.diseaseName} · ${diag.confidence}%');
      await _refresh();
    } catch (_) {
      _snack('Không thể kết nối máy chủ Spring Boot (${SmartFarmApi.baseUrl})');
    }
  }

  @override
  Widget build(BuildContext context) {
    final unread = _snapshot.unreadAlerts;

    return Scaffold(
      appBar: AppBar(
        backgroundColor: const Color(0xFFF7FBF1),
        title: Text(_titles[_tab], style: const TextStyle(fontWeight: FontWeight.w700)),
        actions: [
          IconButton(
            tooltip: 'Cảnh báo',
            onPressed: () => setState(() => _tab = 3),
            icon: Badge(
              isLabelVisible: unread > 0,
              label: Text('$unread'),
              child: const Icon(Icons.notifications_outlined),
            ),
          ),
          const SizedBox(width: 6),
        ],
      ),
      body: IndexedStack(
        index: _tab,
        children: [
          OverviewScreen(
            snapshot: _snapshot,
            onModeChanged: _setMode,
          ),
          ControlScreen(
            snapshot: _snapshot,
            onModeChanged: _setMode,
            onToggleSystem: (sys, on, confirmed) async {
              final res = await _api.controlSystem(sys, on, confirmed: confirmed);
              if (res.applied) await _refresh();
              return res;
            },
            onStopAll: () async {
              await _api.stopAll();
              _snack('Đã tắt tất cả hệ thống');
              await _refresh();
            },
          ),
          ChartsScreen(
            thresholds: _snapshot.thresholds,
            onLoadCharts: (range) async {
              try {
                return await _api.fetchCharts(range);
              } catch (_) {
                return [_snapshot.latestReading];
              }
            },
          ),
          AlertsScreen(
            alerts: _snapshot.alerts,
            onMarkAllRead: () async {
              await _api.markAllAlertsRead();
              _snack('Đã đánh dấu đã đọc');
              await _refresh();
            },
          ),
          SettingsScreen(
            snapshot: _snapshot,
            onSaveThresholds: (cfg) async {
              await _api.updateThresholds(cfg);
              _snack('Đã lưu ngưỡng điều khiển');
              await _refresh();
            },
            onResetThresholds: () async {
              await _api.resetThresholds();
              _snack('Đã khôi phục mặc định');
              await _refresh();
            },
            onTogglePush: (v) async {
              await _api.toggleNotifications(v);
              await _refresh();
            },
            onToggleSimulator: (v) async {
              await _api.toggleSimulator(v);
              _snack(v ? 'Đã bật giả lập ESP32' : 'Đã tắt giả lập — đang chờ ESP32 thật');
              await _refresh();
            },
            onCaptureLeaf: _captureLeaf,
            onToggleConnection: () async {
              await _api.toggleConnection();
              await _refresh();
            },
            serverUrl: SmartFarmApi.baseUrl,
            onChangeServerUrl: (url) async {
              SmartFarmApi.setBaseUrl(url);
              _snack('Đã cập nhật máy chủ: ${SmartFarmApi.baseUrl}');
              await _refresh();
            },
          ),
        ],
      ),
      floatingActionButton: _tab == 0
          ? FloatingActionButton.extended(
              backgroundColor: const Color(0xFFACF4A4),
              foregroundColor: const Color(0xFF002204),
              onPressed: _captureLeaf,
              icon: const Icon(Icons.camera_alt_outlined),
              label: const Text('Chụp lá', style: TextStyle(fontWeight: FontWeight.w700)),
            )
          : null,
      bottomNavigationBar: NavigationBar(
        selectedIndex: _tab,
        onDestinationSelected: (i) => setState(() => _tab = i),
        destinations: [
          const NavigationDestination(icon: Icon(Icons.home_outlined), selectedIcon: Icon(Icons.home), label: 'Tổng quan'),
          const NavigationDestination(icon: Icon(Icons.tune_outlined), selectedIcon: Icon(Icons.tune), label: 'Điều khiển'),
          const NavigationDestination(icon: Icon(Icons.show_chart), label: 'Biểu đồ'),
          NavigationDestination(
            icon: Badge(isLabelVisible: unread > 0, label: Text('$unread'), child: const Icon(Icons.warning_amber_outlined)),
            selectedIcon: Badge(isLabelVisible: unread > 0, label: Text('$unread'), child: const Icon(Icons.warning_amber)),
            label: 'Cảnh báo',
          ),
          const NavigationDestination(icon: Icon(Icons.settings_outlined), selectedIcon: Icon(Icons.settings), label: 'Cài đặt'),
        ],
      ),
    );
  }
}

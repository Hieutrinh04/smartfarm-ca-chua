class ActuatorState {
  final bool heatingOn;
  final bool coolingOn;
  final bool wateringOn;
  final bool soilDryingOn;
  final bool humidifyingOn; // Phun sương khi độ ẩm KK thấp
  final bool ventilatingOn; // Quạt + Cửa sổ khi độ ẩm KK cao
  final bool lampOn;
  final bool fanOn;
  final bool pumpOn;
  final bool mistOn;
  final bool windowOpen;

  ActuatorState({
    required this.heatingOn,
    required this.coolingOn,
    required this.wateringOn,
    required this.soilDryingOn,
    this.humidifyingOn = false,
    this.ventilatingOn = false,
    required this.lampOn,
    required this.fanOn,
    required this.pumpOn,
    required this.mistOn,
    this.windowOpen = false,
  });

  factory ActuatorState.fromJson(Map<String, dynamic> j) => ActuatorState(
        heatingOn: j['heatingOn'] ?? false,
        coolingOn: j['coolingOn'] ?? false,
        wateringOn: j['wateringOn'] ?? false,
        soilDryingOn: j['soilDryingOn'] ?? false,
        humidifyingOn: j['humidifyingOn'] ?? false,
        ventilatingOn: j['ventilatingOn'] ?? false,
        lampOn: j['lampOn'] ?? false,
        fanOn: j['fanOn'] ?? false,
        pumpOn: j['pumpOn'] ?? false,
        mistOn: j['mistOn'] ?? false,
        windowOpen: j['windowOpen'] ?? false,
      );
}

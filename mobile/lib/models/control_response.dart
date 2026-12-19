class ControlResponse {
  final bool applied;
  final bool requiresConfirmation;
  final String? warningMessage;

  ControlResponse({
    required this.applied,
    required this.requiresConfirmation,
    this.warningMessage,
  });

  factory ControlResponse.fromJson(Map<String, dynamic> j) => ControlResponse(
        applied: j['applied'] ?? false,
        requiresConfirmation: j['requiresConfirmation'] ?? false,
        warningMessage: j['warningMessage'],
      );
}

import 'package:flutter_test/flutter_test.dart';
import 'package:smartfarm_cachua/main.dart';

void main() {
  testWidgets('SmartFarmApp renders splash and main shell', (WidgetTester tester) async {
    await tester.pumpWidget(const SmartFarmApp());
    expect(find.text('SmartFarm Cà Chua'), findsOneWidget);
    await tester.pump(const Duration(seconds: 1));
    await tester.pumpAndSettle();
    expect(find.text('Nhà kính cà chua'), findsOneWidget);
  });
}

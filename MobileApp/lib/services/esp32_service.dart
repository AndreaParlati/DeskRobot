import 'dart:convert';
import 'package:http/http.dart' as http;
import 'package:shared_preferences/shared_preferences.dart';
import '../models/task_item.dart';
import '../models/robot_state.dart';

class RobotStatusSnapshot {
  final String state;
  final RobotExpression expression;
  final int? batteryPercent;
  final double? batteryVoltage;
  final bool? lowBattery;
  final String? ip;

  const RobotStatusSnapshot({
    required this.state,
    required this.expression,
    this.batteryPercent,
    this.batteryVoltage,
    this.lowBattery,
    this.ip,
  });
}

class Esp32Service {
  static const String _hostKey = 'esp32_host_ip';
  static const String _defaultHost = 'desk-robot.local';
  static bool isMockMode = true; // Imposta a false per connetterti all'ESP32 reale

  static Future<String> getSavedHost() async {
    final prefs = await SharedPreferences.getInstance();
    return prefs.getString(_hostKey) ?? _defaultHost;
  }

  static Future<void> saveHost(String host) async {
    final prefs = await SharedPreferences.getInstance();
    await prefs.setString(_hostKey, host);
  }

  /// Legge lo stato attuale del robot, l'espressione e i dati batteria (se disponibili)
  static Future<RobotStatusSnapshot?> fetchStatus() async {
    final host = await getSavedHost();

    if (isMockMode) {
      print('[MOCK ESP32] Request GET -> http://$host/api/status');
      await Future.delayed(const Duration(milliseconds: 250));
      return const RobotStatusSnapshot(
        state: 'NEUTRAL',
        expression: RobotExpression.neutral,
        batteryPercent: 85,
        batteryVoltage: 4.05,
        lowBattery: false,
      );
    }

    try {
      final url = Uri.parse('http://$host/api/status');
      final response = await http
          .get(url)
          .timeout(const Duration(seconds: 4));

      if (response.statusCode == 200) {
        final data = jsonDecode(response.body) as Map<String, dynamic>;
        final String stateStr = data['state']?.toString() ?? 'NEUTRAL';
        final String exprStr =
            data['expression']?.toString() ?? data['current_expression']?.toString() ?? stateStr;
        final String? ipStr = data['ip']?.toString();

        final int? batteryPct = data['batteryPercent'] is int
            ? data['batteryPercent'] as int
            : int.tryParse(data['batteryPercent']?.toString() ?? '');

        final double? batteryV = data['batteryVoltage'] is num
            ? (data['batteryVoltage'] as num).toDouble()
            : double.tryParse(data['batteryVoltage']?.toString() ?? '');

        final bool? lowBat = data['lowBattery'] is bool
            ? data['lowBattery'] as bool
            : null;

        return RobotStatusSnapshot(
          state: stateStr,
          expression: _parseExpression(exprStr),
          batteryPercent: batteryPct,
          batteryVoltage: batteryV,
          lowBattery: lowBat,
          ip: ipStr,
        );
      }
      return null;
    } catch (e) {
      print('Errore lettura stato ESP32: $e');
      return null;
    }
  }

  /// Invia una nuova espressione/stato al robot tramite POST /api/expression
  static Future<RobotExpression?> setExpression(RobotExpression expression) async {
    final host = await getSavedHost();
    final String exprName = _expressionToApiString(expression);

    if (isMockMode) {
      print('[MOCK ESP32] Request POST -> http://$host/api/expression ($exprName)');
      await Future.delayed(const Duration(milliseconds: 300));
      return expression;
    }

    try {
      final url = Uri.parse('http://$host/api/expression');
      final response = await http
          .post(
            url,
            headers: {'Content-Type': 'application/json'},
            body: jsonEncode({'expression': exprName}),
          )
          .timeout(const Duration(seconds: 5));

      if (response.statusCode == 200) {
        final data = jsonDecode(response.body) as Map<String, dynamic>;
        final String returnedExpr = data['expression']?.toString() ?? exprName;
        return _parseExpression(returnedExpr);
      }
      return null;
    } catch (e) {
      print('Errore invio espressione ESP32: $e');
      return null;
    }
  }

  /// Mantiene compatibilità con chiamate esistenti recuperando lo stato reale via GET /api/status
  static Future<RobotExpression?> updateRobotState({
    required List<TaskItem> tasks,
  }) async {
    final snapshot = await fetchStatus();
    return snapshot?.expression;
  }

  static Future<bool> sendWifiCredentials({
    required String ssid,
    required String password,
  }) async {
    final host = await getSavedHost();

    if (isMockMode) {
      print('[MOCK ESP32] Sending Wifi SSID: $ssid');
      await Future.delayed(const Duration(seconds: 1));
      return true;
    }

    try {
      final url = Uri.parse('http://$host/api/wifi');
      final response = await http
          .post(
            url,
            headers: {'Content-Type': 'application/json'},
            body: jsonEncode({'ssid': ssid, 'password': password}),
          )
          .timeout(const Duration(seconds: 5));

      return response.statusCode == 200;
    } catch (e) {
      print('Errore invio credenziali Wi-Fi: $e');
      return false;
    }
  }

  static String _expressionToApiString(RobotExpression expr) {
    switch (expr) {
      case RobotExpression.happy:
        return 'HAPPY';
      case RobotExpression.sleepy:
        return 'SLEEPY';
      case RobotExpression.neutral:
      default:
        return 'NEUTRAL';
    }
  }

  static RobotExpression _parseExpression(String str) {
    switch (str.toUpperCase()) {
      case 'HAPPY':
        return RobotExpression.happy;
      case 'SLEEPY':
        return RobotExpression.sleepy;
      case 'NEUTRAL':
      default:
        return RobotExpression.neutral;
    }
  }
}
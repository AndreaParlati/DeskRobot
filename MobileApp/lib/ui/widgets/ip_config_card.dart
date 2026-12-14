import 'package:flutter/material.dart';
import '../../services/esp32_service.dart';

class IpConfigCard extends StatelessWidget {
  final TextEditingController controller;
  final VoidCallback onSetupWifiPressed;

  const IpConfigCard({
    super.key,
    required this.controller,
    required this.onSetupWifiPressed,
  });

  @override
  Widget build(BuildContext context) {
    return Card(
      elevation: 2,
      child: Padding(
        padding: const EdgeInsets.all(12.0),
        child: Row(
          children: [
            Expanded(
              child: TextField(
                controller: controller,
                decoration: const InputDecoration(
                  labelText: "Indirizzo Robot / Host",
                  hintText: "desk-robot.local",
                  prefixIcon: Icon(Icons.dns),
                  border: OutlineInputBorder(),
                  isDense: true,
                ),
                onChanged: (value) {
                  final trimmed = value.trim();
                  if (trimmed.isNotEmpty) {
                    Esp32Service.saveHost(trimmed);
                  }
                },
              ),
            ),
            const SizedBox(width: 8),
            IconButton(
              icon: const Icon(Icons.wifi_find),
              tooltip: "Configura Wi-Fi Robot",
              onPressed: onSetupWifiPressed,
            ),
          ],
        ),
      ),
    );
  }
}
#!/bin/bash
# Test manuel pour vérifier le comportement avec un gros fichier

echo "🧪 Test POST Too Large - Analyse manuelle"

# Créer un fichier de 15MB
echo "Création d'un fichier de 15MB..."
dd if=/dev/zero of=/tmp/test_15mb.bin bs=1M count=15 2>/dev/null

echo "Test avec curl verbose..."
curl -v -X POST \
  -H "Content-Type: application/octet-stream" \
  --data-binary @/tmp/test_15mb.bin \
  http://localhost:8080/uploads \
  2>&1 | grep -E "(HTTP|Content-Length|Connection|Error)"

echo ""
echo "Ce que vous devriez voir :"
echo "- HTTP/1.1 413 Payload Too Large (au lieu de connection reset)"
echo "- Un message d'erreur propre"

# Nettoyer
rm -f /tmp/test_15mb.bin
#!/bin/bash
# deep_debug_413.sh - Debug approfondi

echo "🔍 Debug Approfondi - POST Too Large"

# 1. Vérifier la config
echo "1. Configuration actuelle :"
echo "   client_max_body_size dans test.conf :"
grep -C 3 "client_max_body_size" test.conf || echo "   ❌ NON TROUVÉ"

echo ""
echo "2. Créer fichiers de test de différentes tailles :"

# Très petit (devrait marcher)
echo "tiny data" > /tmp/tiny.txt
echo "   tiny.txt : $(wc -c < /tmp/tiny.txt) bytes"

# 500KB (devrait marcher si limit = 1m)
dd if=/dev/zero of=/tmp/medium.bin bs=1K count=500 2>/dev/null
echo "   medium.bin : $(wc -c < /tmp/medium.bin) bytes"

# 2MB (devrait échouer si limit = 1m)
dd if=/dev/zero of=/tmp/large.bin bs=1M count=2 2>/dev/null
echo "   large.bin : $(wc -c < /tmp/large.bin) bytes"

echo ""
echo "3. Tests progressifs :"

echo "   A. Tiny file ($(wc -c < /tmp/tiny.txt) bytes) :"
response=$(curl -s -w "HTTPCODE:%{http_code}" -X POST -H "Content-Type: text/plain" --data-binary @/tmp/tiny.txt http://localhost:8080/uploads 2>&1)
echo "      Response: $response"

echo ""
echo "   B. Medium file ($(wc -c < /tmp/medium.bin) bytes) :"
response=$(curl -s -w "HTTPCODE:%{http_code}" -X POST -H "Content-Type: application/octet-stream" --data-binary @/tmp/medium.bin http://localhost:8080/uploads 2>&1)
echo "      Response: $response"

echo ""
echo "   C. Large file ($(wc -c < /tmp/large.bin) bytes) :"
response=$(curl -s -w "HTTPCODE:%{http_code}" -X POST -H "Content-Type: application/octet-stream" --data-binary @/tmp/large.bin http://localhost:8080/uploads 2>&1)
echo "      Response: $response"

echo ""
echo "4. Test avec timeout pour voir si le serveur répond :"
echo "   Large file avec timeout 5s :"
timeout 5 curl -v -X POST -H "Content-Type: application/octet-stream" --data-binary @/tmp/large.bin http://localhost:8080/uploads 2>&1 | grep -E "(HTTP|curl:|timeout|Connection)"

echo ""
echo "5. Vérifier les logs serveur (regardez la console du serveur)"

# Nettoyer
rm -f /tmp/tiny.txt /tmp/medium.bin /tmp/large.bin
#!/bin/bash
# quick_test.sh - Test rapide

BASE_URL="http://localhost:8080"
echo "🚀 Test rapide WebServ"

curl -s $BASE_URL/ > /dev/null && echo "✅ GET: OK" || echo "❌ GET: FAIL"
echo "test" | curl -s -X POST --data-binary @- $BASE_URL/uploads > /dev/null && echo "✅ POST: OK" || echo "❌ POST: FAIL"
curl -s $BASE_URL/cgi-bin/hello.php | grep -q "Hello" && echo "✅ CGI: OK" || echo "❌ CGI: FAIL"
echo "🏁 Test terminé"

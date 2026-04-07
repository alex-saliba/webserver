#!/bin/bash
# debug_rest_test.sh - Tests REST avec codes de retour détaillés

BASE_URL="http://localhost:8080"
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

# Vérifier que le serveur est lancé
echo -e "${BLUE}🔍 Vérification du serveur...${NC}"
if ! curl -s --connect-timeout 2 $BASE_URL/ > /dev/null; then
    echo -e "${RED}❌ Serveur non accessible sur $BASE_URL${NC}"
    echo "   Lancez d'abord: ./webserv test.conf"
    exit 1
fi
echo -e "${GREEN}✅ Serveur accessible${NC}"

# Fonction de test détaillée
test_detailed() {
    local name="$1"
    local expected="$2"
    local cmd="$3"
    
    echo -e "${BLUE}🧪 Test: $name${NC}"
    echo "   Command: curl $cmd"
    echo -n "   Expected: $expected, Got: "
    
    # Créer fichier temporaire pour la réponse
    temp_response="/tmp/webserv_response_$$"
    temp_headers="/tmp/webserv_headers_$$"
    
    # Exécuter avec tous les détails
    http_code=$(curl -s -w "%{http_code}" -D "$temp_headers" -o "$temp_response" $cmd 2>&1)
    
    # Afficher le code de retour
    if [[ "$http_code" =~ ^$expected$ ]]; then
        echo -e "${GREEN}$http_code ✅ PASS${NC}"
        ((PASSED++))
    else
        echo -e "${RED}$http_code ❌ FAIL${NC}"
        ((FAILED++))
    fi
    
    # Afficher les headers importants
    if [ -f "$temp_headers" ]; then
        echo "   Headers:"
        grep -E "^(HTTP|Content-Type|Content-Length|Location)" "$temp_headers" | sed 's/^/     /' | head -3
    fi
    
    # Afficher début de la réponse si c'est une erreur
    if [[ ! "$http_code" =~ ^$expected$ ]] && [ -f "$temp_response" ]; then
        echo "   Response (first 200 chars):"
        head -c 200 "$temp_response" | sed 's/^/     /'
        echo
    fi
    
    echo ""
    
    # Nettoyer
    rm -f "$temp_response" "$temp_headers"
    ((TOTAL++))
}

echo -e "${YELLOW}🌐 Tests REST WebServ - Mode Debug${NC}"
echo "======================================="

# Compteurs
PASSED=0
FAILED=0
TOTAL=0

# Créer fichiers de test s'ils n'existent pas
[ ! -f "tests/test_files/small.txt" ] && echo "Hello World Test" > tests/test_files/small.txt
[ ! -f "tests/test_files/data.json" ] && echo '{"name":"test","value":123}' > tests/test_files/data.json
[ ! -f "tests/test_files/large.bin" ] && dd if=/dev/zero of=tests/test_files/large.bin bs=1M count=1 2>/dev/null
[ ! -f "tests/test_files/toolarge.bin" ] && dd if=/dev/zero of=tests/test_files/toolarge.bin bs=1M count=15 2>/dev/null

echo -e "\n${YELLOW}📖 Tests GET${NC}"
test_detailed "GET root page" "200" "$BASE_URL/"
test_detailed "GET static file" "200" "$BASE_URL/index.html"
test_detailed "GET 404 error" "404" "$BASE_URL/nonexistent.html"
test_detailed "GET directory" "200" "$BASE_URL/files/"

echo -e "\n${YELLOW}📤 Tests POST${NC}"
test_detailed "POST small file" "201" "-X POST -H 'Content-Type: text/plain' --data-binary @tests/test_files/small.txt $BASE_URL/uploads"
test_detailed "POST JSON" "201" "-X POST -H 'Content-Type: application/json' -d @tests/test_files/data.json $BASE_URL/uploads"
test_detailed "POST large file (1MB)" "201" "-X POST -H 'Content-Type: application/octet-stream' --data-binary @tests/test_files/large.bin $BASE_URL/uploads"
test_detailed "POST too large (15MB)" "413" "-X POST -H 'Content-Type: application/octet-stream' --data-binary @tests/test_files/toolarge.bin $BASE_URL/uploads"

echo -e "\n${YELLOW}🗑️ Tests DELETE${NC}"
# Créer fichier à supprimer
echo "Delete me" > www/uploads/delete_test.txt 2>/dev/null || true
test_detailed "DELETE existing file" "204" "-X DELETE $BASE_URL/uploads/delete_test.txt"
test_detailed "DELETE non-existent" "404" "-X DELETE $BASE_URL/uploads/nonexistent.txt"
test_detailed "DELETE directory" "403|405|404" "-X DELETE $BASE_URL/uploads/"

echo -e "\n${YELLOW}⚠️ Tests d'Erreur${NC}"
test_detailed "Method not allowed" "405|404" "-X PUT $BASE_URL/files/"
test_detailed "Path traversal" "403|404" "$BASE_URL/../../../etc/passwd"

echo -e "\n${YELLOW}🔧 Tests CGI${NC}"
test_detailed "CGI PHP" "200" "$BASE_URL/cgi-bin/hello.php"
test_detailed "CGI Python" "200" "$BASE_URL/cgi-bin/hello.py"
test_detailed "CGI POST" "200" "-X POST -d 'name=test&value=123' $BASE_URL/cgi-bin/params.py"

echo -e "\n${YELLOW}📊 RÉSULTATS FINAUX${NC}"
echo "================================"
echo -e "Tests passés: ${GREEN}$PASSED${NC}/$TOTAL"
echo -e "Tests échoués: ${RED}$FAILED${NC}/$TOTAL"

if [ $FAILED -eq 0 ]; then
    echo -e "${GREEN}🎉 TOUS LES TESTS SONT PASSÉS!${NC}"
else
    echo -e "${YELLOW}💡 Points d'amélioration:${NC}"
    echo "- Codes d'erreur HTTP plus précis (403, 405, 413)"
    echo "- Gestion des méthodes non autorisées"
    echo "- Limitation de taille des requêtes"
fi

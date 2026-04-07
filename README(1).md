# 📋 Plan étape par étape : GET Request Flow

## 🎯 Vue d'ensemble
Le module GET sert à récupérer et servir des ressources statiques (fichiers, répertoires) en respectant la configuration du serveur.

---

## 🚀 **ÉTAPE 1 : Point d'entrée**
### `handleGetRequest(client, server)`

```
INPUT: Client (contient request_path) + Server (contient config)
```

**1.1** Récupérer le chemin demandé
```cpp
request_path = client.getRequestPath()  // Ex: "/images/photo.jpg"
```

**1.2** Trouver la location correspondante
```cpp
location = server.matchLocation(request_path)
// Cherche la config qui correspond au path
// Ex: location "/images/" pour "/images/photo.jpg"
```

**1.3** Vérifications de sécurité
- ❌ **Pas de location** → `404 No matching location found`
- ❌ **GET non autorisé** → `405 Method Not Allowed` 
- ✅ **Redirection configurée** → `301/302 avec Location header`

---

## 🔒 **ÉTAPE 2 : Construction du chemin physique**

**2.1** Construire le chemin complet
```cpp
root = location->getRoot()              // Ex: "./www"
full_path = root + request_path         // Ex: "./www/images/photo.jpg"
```

**2.2** Protection contre path traversal
```cpp
if (full_path.find("..") != std::npos)  // Bloquer ../../../etc/passwd
    return 403 Access denied
```

**2.3** Vérifier existence du fichier/dossier
```cpp
stat(full_path.c_str(), &path_stat)     // Système UNIX
```
- ❌ **N'existe pas** → `404 File not found`

---

## 🗂️ **ÉTAPE 3 : Déterminer le type de ressource**

### **3A. C'est un FICHIER** `S_ISREG(path_stat.st_mode)`
```
full_path = "./www/images/photo.jpg"
↓
serveFile(full_path)
```

### **3B. C'est un RÉPERTOIRE** `S_ISDIR(path_stat.st_mode)`
```
full_path = "./www/images/"
↓
serveDirectory(full_path, request_path, autoindex)
```

### **3C. Autre type** (pipe, device, etc.)
```
↓
403 Forbidden
```

---

## 📄 **BRANCHE A : Servir un fichier**
### `serveFile(file_path)`

**A.1** Vérifier existence
```cpp
fileExists(file_path)  // Double vérification
```

**A.2** Lire le contenu
```cpp
content = readFile(file_path)
```
- **`readFile()`** :
  - Ouvre en mode binaire `std::ios::binary`
  - Lit tout avec `file.rdbuf()`
  - Retourne string complète

**A.3** Déterminer Content-Type
```cpp
content_type = getContentType(file_path)
```
- **`getContentType()`** :
  - Extrait extension `.jpg`
  - Map vers MIME type `image/jpeg`
  - Défaut : `application/octet-stream`

**A.4** Construire réponse HTTP
```cpp
Response response(200)
response.addDefaultHeaders()           // Date, Server, Connection
response.setBody(content, content_type) // + Content-Length auto
return response
```

---

## 📁 **BRANCHE B : Servir un répertoire**
### `serveDirectory(dir_path, request_path, autoindex)`

**B.1** Chercher fichier index
```cpp
index_files = ["index.html", "index.htm", "default.html"]
index_file = findIndexFile(dir_path, index_files)
```
- **`findIndexFile()`** :
  - Teste `./www/images/index.html`
  - Teste `./www/images/index.htm`
  - Teste `./www/images/default.html`
  - Retourne premier trouvé ou ""

**B.2** Si fichier index trouvé
```cpp
if (!index_file.empty())
    return serveFile(index_file)  // Récursion vers branche A
```

**B.3** Si pas d'index ET autoindex=true
```cpp
return generateDirectoryListing(dir_path, request_path)
```

**B.4** Si pas d'index ET autoindex=false
```cpp
return 403 Directory listing disabled
```

---

## 🗂️ **SOUS-BRANCHE B.3 : Générer listing HTML**
### `generateDirectoryListing(dir_path, request_path)`

**B.3.1** Ouvrir répertoire
```cpp
DIR* dir = opendir(dir_path.c_str())
```

**B.3.2** Générer HTML de base
```html
<!DOCTYPE html>
<html>
<head><title>Directory listing for /images/</title></head>
<body><h1>Directory listing for /images/</h1><ul>
```

**B.3.3** Ajouter lien parent (si pas racine)
```html
<li><a href="../">../</a></li>
```

**B.3.4** Lister chaque entrée
```cpp
while ((entry = readdir(dir)) != NULL) {
    filename = entry->d_name
    // Ignorer "." et ".."
    
    if (S_ISDIR(file_stat.st_mode))
        <li><a href="/images/subfolder/">subfolder/</a></li>
    else
        <li><a href="/images/photo.jpg">photo.jpg</a></li>
}
```

**B.3.5** Fermer HTML et retourner
```html
</ul><hr><p><em>webserv/1.0</em></p></body></html>
```

---

## 🔄 **Récapitulatif du flux complet**

```mermaid
graph TD
    A[handleGetRequest] --> B{Location trouvée?}
    B -->|Non| C[404 Not Found]
    B -->|Oui| D{GET autorisé?}
    D -->|Non| E[405 Method Not Allowed]
    D -->|Oui| F{Redirection?}
    F -->|Oui| G[301/302 Redirect]
    F -->|Non| H[Construire full_path]
    H --> I{Path traversal?}
    I -->|Oui| J[403 Access Denied]
    I -->|Non| K{Fichier existe?}
    K -->|Non| L[404 File Not Found]
    K -->|Oui| M{Type de ressource?}
    M -->|Fichier| N[serveFile]
    M -->|Répertoire| O[serveDirectory]
    M -->|Autre| P[403 Forbidden]
    
    N --> N1[readFile]
    N1 --> N2[getContentType]
    N2 --> N3[Response 200 + body]
    
    O --> O1{Index file exists?}
    O1 -->|Oui| N
    O1 -->|Non| O2{Autoindex enabled?}
    O2 -->|Non| O3[403 Directory listing disabled]
    O2 -->|Oui| O4[generateDirectoryListing]
    O4 --> O5[Response 200 + HTML listing]
```

---

## 🎯 **Messages DEBUG dans le flux**

```cpp
// SEUL message DEBUG conservé (informatif, pas verbeux)
std::cout << "[DEBUG] GET request: " << request_path << " → " << location->getPath() << std::endl;

// Exemples de sortie :
// [DEBUG] GET request: /images/photo.jpg → /images/
// [DEBUG] GET request: /api/data.json → /api/
// [DEBUG] GET request: / → /
```

---

## 🚨 **Codes d'erreur possibles**

| Code | Raison | Où ça arrive |
|------|--------|--------------|
| 200 | OK | Fichier servi ou listing généré |
| 301/302 | Redirect | Location a une redirection configurée |
| 403 | Forbidden | Path traversal, listing désactivé, type fichier non supporté |
| 404 | Not Found | Pas de location, fichier/dossier inexistant |
| 405 | Method Not Allowed | GET non autorisé dans cette location |

Ce plan montre clairement le cheminement logique et les points de décision du module GET ! 🎯




===============================================================================================================================================
===============================================================================================================================================
===============================================================================================================================================
===============================================================================================================================================
===============================================================================================================================================


# 📋 Plan étape par étape : POST Request Flow

## 🎯 Vue d'ensemble
Le module POST gère l'upload de fichiers vers le serveur, supportant deux formats :
- **Simple upload** : Un seul fichier dans le body
- **Multipart upload** : Plusieurs fichiers + données de formulaire

---

## 🚀 **ÉTAPE 1 : Point d'entrée**
### `handlePostRequest(client, server)`

```
INPUT: Client (contient body + headers) + Server (contient config)
```

**1.1** Récupérer le chemin demandé
```cpp
request_path = client.getRequestPath()  // Ex: "/upload"
```

**1.2** Trouver la location correspondante
```cpp
location = server.matchLocation(request_path)
// Cherche la config qui correspond au path d'upload
// Ex: location "/upload" pour "/upload"
```

**1.3** Vérifications de sécurité et permissions
- ❌ **Pas de location** → `404 No matching location found`
- ❌ **POST non autorisé** → `405 Method Not Allowed` 
- ❌ **Upload désactivé** → `403 Upload not enabled for this location`

---

## 📦 **ÉTAPE 2 : Validation du body**

**2.1** Récupérer les données
```cpp
body = client.getBody()           // Contenu du fichier/formulaire
contentType = client.getContentType()  // "image/jpeg" ou "multipart/form-data"
```

**2.2** Vérifications de base
```cpp
if (body.empty())
    return 400 Bad Request: No data received

// Vérifier taille maximum configurée
maxSize = location->getClientMaxBodySize()
if (body.size() > maxSize)
    return 413 Payload Too Large
```

**2.3** Déterminer le type d'upload
```cpp
if (contentType.find("multipart/form-data") != std::npos)
    → handleMultipartUpload()
else
    → handleSimpleUpload()
```

---

## 📁 **BRANCHE A : Upload simple (non-multipart)**
### `handleSimpleUpload(client, location, body, contentType)`

**A.1** Préparer le stockage
```cpp
uploadStore = location->getUploadStore()  // Ex: "./www/uploads"
filename = generateUniqueFilename(contentType)
fullPath = uploadStore + "/" + filename
```

**A.2** `generateUniqueFilename(contentType)` :
```cpp
// Génère : upload_20250129_143542.jpg
timestamp = getCurrentTimestamp()         // "20250129_143542"
extension = getExtensionFromContentType() // ".jpg" depuis "image/jpeg"
return "upload_" + timestamp + extension
```

**A.3** Sauvegarder le fichier
```cpp
success = saveFile(fullPath, body)
```

**A.4** Générer la réponse
```cpp
if (success)
    return 201 Created + "Location: /uploads/filename"
else
    return 500 Failed to save file
```

---

## 📋 **BRANCHE B : Upload multipart (formulaires)**
### `handleMultipartUpload(client, location, body, contentType)`

**B.1** Extraire le boundary
```cpp
// Content-Type: multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW
boundary = extraire "boundary=" du Content-Type
delimiter = "--" + boundary
```

**B.2** Initialiser les collections
```cpp
vector<string> savedFiles      // Liste des fichiers sauvés
vector<pair> formFields        // Champs de formulaire (nom=valeur)
```

**B.3** Parser chaque section multipart
```cpp
pos = body.find(delimiter)    // Trouver premier délimiteur

while (true) {
    // Trouver la section suivante
    next_delimiter = body.find(delimiter, pos)
    part_data = body.substr(pos, next_delimiter - pos)
    
    // Parser cette section
    part = parseMultipartPart(part_data)
    
    if (part.isFile)
        → Sauvegarder le fichier
    else
        → Stocker dans formFields
        
    pos = next_delimiter
    if (trouve "--" à la fin) break  // Délimiteur final
}
```

---

## 🔍 **SOUS-BRANCHE B.3 : Parser une section multipart**
### `parseMultipartPart(part_data)`

**B.3.1** Structure d'une section multipart :
```
Content-Disposition: form-data; name="avatar"; filename="photo.jpg"
Content-Type: image/jpeg

[BINARY DATA]
```

**B.3.2** Séparer headers et données
```cpp
separator = part_data.find("\r\n\r\n")
headers = part_data.substr(0, separator)
data = part_data.substr(separator + 4)
```

**B.3.3** Parser les headers
```cpp
parsePartHeaders(headers, part)
part.data = data
```

**B.3.4** `parsePartHeaders()` :
```cpp
// Parse chaque ligne
if (line.find("Content-Disposition:") == 0)
    parseContentDisposition(line, part)
else if (line.find("Content-Type:") == 0)
    part.contentType = extraire_valeur()
```

**B.3.5** `parseContentDisposition()` :
```cpp
// Content-Disposition: form-data; name="avatar"; filename="photo.jpg"

// Extraire name="avatar"
part.name = extraire_entre_guillemets("name=")

// Extraire filename="photo.jpg" (optionnel)
if (trouve "filename=")
    part.filename = extraire_entre_guillemets("filename=")
    part.isFile = true
```

---

## 💾 **ÉTAPE 3 : Sauvegarde des fichiers**

### **3A. Pour un fichier multipart :**
```cpp
if (part.isFile) {
    safeFilename = generateSafeFilename(uploadStore, part.filename)
    fullPath = uploadStore + "/" + safeFilename
    saveFile(fullPath, part.data)
    savedFiles.push_back(safeFilename)
}
```

### **3B. `generateSafeFilename()` - Éviter les collisions :**
```cpp
// Si "photo.jpg" existe déjà :
if (fileExists("./uploads/photo.jpg"))
    essayer "photo(1).jpg"
    si existe, essayer "photo(2).jpg"
    etc. jusqu'à trouver un nom libre
```

### **3C. `saveFile()` - Écriture sécurisée :**
```cpp
ofstream file(path, ios::binary)  // Mode binaire important
file.write(content.c_str(), content.size())
file.close()
return !file.fail()  // Vérifier succès
```

---

## 🔄 **Récapitulatif du flux complet**

```mermaid
graph TD
    A[handlePostRequest] --> B{Location trouvée?}
    B -->|Non| C[404 Not Found]
    B -->|Oui| D{POST autorisé?}
    D -->|Non| E[405 Method Not Allowed]
    D -->|Oui| F{Upload activé?}
    F -->|Non| G[403 Upload not enabled]
    F -->|Oui| H{Body vide?}
    H -->|Oui| I[400 No data received]
    H -->|Non| J{Taille > limite?}
    J -->|Oui| K[413 Payload Too Large]
    J -->|Non| L{Type de contenu?}
    
    L -->|multipart/form-data| M[handleMultipartUpload]
    L -->|Autre| N[handleSimpleUpload]
    
    N --> N1[generateUniqueFilename]
    N1 --> N2[saveFile]
    N2 --> N3[201 Created + Location header]
    
    M --> M1[Extraire boundary]
    M1 --> M2[Parser chaque section]
    M2 --> M3[parseMultipartPart]
    M3 --> M4{Type de section?}
    M4 -->|Fichier| M5[generateSafeFilename + saveFile]
    M4 -->|Form field| M6[Stocker dans formFields]
    M5 --> M7[201 Created + résumé]
    M6 --> M7
```

---

## 📝 **Exemples concrets**

### **Upload simple (curl) :**
```bash
curl -X POST -H "Content-Type: image/jpeg" \
     --data-binary @photo.jpg \
     http://localhost:8080/upload

# Résultat : ./uploads/upload_20250129_143542.jpg
```

### **Upload multipart (formulaire HTML) :**
```html
<form method="POST" enctype="multipart/form-data" action="/upload">
    <input type="text" name="username" value="john">
    <input type="file" name="avatar" value="photo.jpg">
    <input type="file" name="document" value="cv.pdf">
</form>
```

**Parsing résultant :**
```
Section 1: name="username", data="john" → formFields
Section 2: name="avatar", filename="photo.jpg", isFile=true → savedFiles
Section 3: name="document", filename="cv.pdf", isFile=true → savedFiles
```

---

## 🎯 **Message DEBUG dans le flux**

```cpp
// SEUL message DEBUG conservé (informatif, pas verbeux)
std::cout << "[DEBUG] POST upload: " << body.size() << " bytes → " << location->getPath() << std::endl;

// Exemples de sortie :
// [DEBUG] POST upload: 2048576 bytes → /upload
// [DEBUG] POST upload: 15630 bytes → /api/upload
```

---

## 🚨 **Codes d'erreur possibles**

| Code | Raison | Où ça arrive |
|------|--------|--------------|
| 201 | Created | Fichier(s) uploadé(s) avec succès |
| 400 | Bad Request | Body vide, boundary manquant, format invalide |
| 403 | Forbidden | Upload non activé dans cette location |
| 404 | Not Found | Pas de location correspondante |
| 405 | Method Not Allowed | POST non autorisé dans cette location |
| 413 | Payload Too Large | Taille body > client_max_body_size |
| 500 | Internal Server Error | Erreur écriture fichier, permissions |

---

## 🔑 **Points clés à retenir :**

1. **Deux modes distincts** : Simple upload vs Multipart
2. **Validation en cascade** : Location → Permissions → Taille → Format
3. **Gestion des collisions** : Renommage automatique (1), (2), etc.
4. **Noms uniques** : Timestamp pour éviter conflits
5. **Sécurité** : Validation upload_enable + client_max_body_size
6. **Formats supportés** : Auto-détection extension via Content-Type

Ce plan montre clairement les deux chemins possibles et la complexité du parsing multipart ! 🎯




===============================================================================================================================================
===============================================================================================================================================
===============================================================================================================================================
===============================================================================================================================================
===============================================================================================================================================


# 🗑️ Méthode DELETE - Guide étape par étape

## 📋 Vue d'ensemble
La méthode DELETE supprime une ressource spécifiée par l'URI. Elle doit être **idempotente** : supprimer plusieurs fois la même ressource donne le même résultat.

## 🔄 Flux de traitement DELETE

### 1️⃣ **Réception de la requête**
```http
DELETE /uploads/document.pdf HTTP/1.1
Host: localhost:8080
```

### 2️⃣ **Matching de location**
```cpp
const Location* location = server.matchLocation(request_path);
if (!location) {
    return Response::createErrorResponse(404, "No matching location found");
}
```
**📍 Trouve la location correspondant au chemin demandé**

### 3️⃣ **Vérification des permissions de méthode**
```cpp
if (!location->isMethodAllowed("DELETE")) {
    return Response::createErrorResponse(405, "Method Not Allowed");
}
```
**🚫 Vérifie que DELETE est autorisé sur cette location**

### 4️⃣ **Construction du chemin complet**
```cpp
std::string root = location->getRoot();           // "./www"
std::string full_path = root + request_path;      // "./www/uploads/document.pdf"
```
**📁 Combine le root de la location avec le chemin demandé**

### 5️⃣ **Vérifications de sécurité**
```cpp
if (!isPathSafe(full_path, root)) {
    return Response::createErrorResponse(403, "Access denied");
}
```
**🛡️ Protège contre les attaques de path traversal (`../../../etc/passwd`)**

### 6️⃣ **Vérification d'existence**
```cpp
struct stat file_stat;
if (stat(full_path.c_str(), &file_stat) != 0) {
    return Response::createErrorResponse(404, "File not found");
}
```
**🔍 Vérifie que la ressource existe sur le filesystem**

### 7️⃣ **Vérification du type de ressource**
```cpp
if (!S_ISREG(file_stat.st_mode)) {
    if (S_ISDIR(file_stat.st_mode)) {
        return Response::createErrorResponse(403, "Cannot delete directory");
    } else {
        return Response::createErrorResponse(403, "Cannot delete this type of resource");
    }
}
```
**📂 Refuse la suppression de répertoires et autres ressources non-fichiers**

### 8️⃣ **Vérification des permissions filesystem**
```cpp
if (access(full_path.c_str(), W_OK) != 0) {
    return Response::createErrorResponse(403, "Permission denied");
}
```
**🔐 Vérifie les permissions d'écriture sur le fichier**

### 9️⃣ **Suppression effective**
```cpp
if (unlink(full_path.c_str()) == 0) {
    Response response(204);
    response.addDefaultHeaders();
    return response;
} else {
    return Response::createErrorResponse(500, "Failed to delete file");
}
```
**✂️ Supprime le fichier et retourne le statut approprié**

## 📊 Codes de réponse HTTP

| Code | Signification | Cas d'usage |
|------|---------------|-------------|
| **204** | No Content | ✅ Suppression réussie |
| **404** | Not Found | ❌ Fichier inexistant |
| **403** | Forbidden | 🚫 Permissions insuffisantes, répertoire, sécurité |
| **405** | Method Not Allowed | 🚫 DELETE non autorisé sur cette location |
| **500** | Internal Server Error | ⚠️ Erreur système lors de la suppression |

## 🔒 Aspects sécurité

### **Path Traversal Protection**
```cpp
bool isPathSafe(const std::string& full_path, const std::string& root) {
    // Bloquer ../../../etc/passwd
    if (full_path.find("..") != std::string::npos) {
        return false;
    }
    
    // Vérifier que le chemin reste dans le root
    if (full_path.find(root) != 0) {
        return false;
    }
    
    return true;
}
```

### **Types de ressources autorisées**
- ✅ **Fichiers réguliers** : suppression autorisée
- ❌ **Répertoires** : refus avec 403
- ❌ **Liens symboliques** : refus avec 403
- ❌ **Fichiers spéciaux** : refus avec 403

## 🧪 Cas de test essentiels

### **✅ Succès (204)**
```bash
# Créer un fichier
echo "test" > www/uploads/test.txt

# Le supprimer
curl -X DELETE http://localhost:8080/uploads/test.txt
# → 204 No Content
```

### **❌ Erreurs courantes**

#### **404 - Fichier inexistant**
```bash
curl -X DELETE http://localhost:8080/uploads/nonexistent.txt
# → 404 Not Found
```

#### **403 - Répertoire**
```bash
curl -X DELETE http://localhost:8080/uploads/
# → 403 Forbidden
```

#### **403 - Path traversal**
```bash
curl -X DELETE http://localhost:8080/uploads/../../../etc/passwd
# → 403 Access denied
```

#### **405 - Méthode non autorisée**
```bash
# Si location / autorise seulement GET
curl -X DELETE http://localhost:8080/index.html
# → 405 Method Not Allowed
```

## 🔧 Configuration nginx-style

```nginx
location /uploads {
    methods GET POST DELETE;    # DELETE autorisé
    root ./www;
    upload_enable on;
    upload_store ./www/uploads;
}

location / {
    methods GET;               # DELETE non autorisé
    root ./www;
    index index.html;
}
```

## 🎯 Bonnes pratiques

### **1. Idempotence**
- Supprimer un fichier déjà supprimé → 404 (pas d'erreur)
- Le résultat doit être le même à chaque appel

### **2. Atomicité**
- La suppression doit être complète ou échouer entièrement
- Pas de suppression partielle

### **3. Logs de sécurité**
```cpp
if (full_path.find("..") != std::string::npos) {
    std::cout << "[SECURITY] Path traversal attempt: " << request_path << std::endl;
    return 403;
}
```

### **4. Gestion d'erreurs robuste**
```cpp
if (unlink(path.c_str()) != 0) {
    std::cerr << "[ERROR] Delete failed: " << strerror(errno) << std::endl;
    return 500;
}
```

## 🔍 Debug et diagnostics

### **Traces utiles**
```cpp
std::cout << "[DEBUG] DELETE request_path: " << request_path << std::endl;
std::cout << "[DEBUG] Full path: " << full_path << std::endl;
std::cout << "[DEBUG] File exists: " << (access(full_path.c_str(), F_OK) == 0) << std::endl;
std::cout << "[DEBUG] Write permission: " << (access(full_path.c_str(), W_OK) == 0) << std::endl;
```

### **Tests avec curl**
```bash
# Test basique
curl -v -X DELETE http://localhost:8080/uploads/test.txt

# Voir juste le code de retour
curl -s -w "%{http_code}" -X DELETE http://localhost:8080/uploads/test.txt -o /dev/null

# Test avec headers complets
curl -i -X DELETE http://localhost:8080/uploads/test.txt
```

## 📚 Conformité RFC

La méthode DELETE suit **RFC 7231 Section 4.3.5** :
- Doit être **idempotente**
- **204 No Content** pour succès sans body
- **404** si la ressource n'existe pas
- **403** si les permissions sont insuffisantes

## ⚡ Performance

### **Optimisations possibles**
- Cache des vérifications de permissions
- Suppression asynchrone pour gros fichiers
- Limitation du taux de suppression (rate limiting)

### **Métriques à surveiller**
- Nombre de suppressions par seconde
- Taille totale des fichiers supprimés
- Tentatives de path traversal bloquées



===============================================================================================================================================
===============================================================================================================================================
===============================================================================================================================================
===============================================================================================================================================
===============================================================================================================================================



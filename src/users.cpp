#include "users.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
#include "glob.h" 

// ===== FILE OPERATIONS =====
bool loadUsers(JsonDocument &doc)
{
    File file = LittleFS.open(USERS_FILE, "r");
    if (!file)
        return false;

    DeserializationError err = deserializeJson(doc, file);
    file.close();
    return !err;
}

bool saveUsers(JsonDocument &doc)
{
    File file = LittleFS.open(USERS_FILE, "w");
    if (!file)
        return false;

    serializeJson(doc, file);
    file.close();
    return true;
}

// ===== USER CHECK =====
bool userExists(const String &username)
{
    JsonDocument doc;
    if (!loadUsers(doc))
        return false;

    for (JsonObject user : doc["users"].as<JsonArray>())
    {
        if (user["username"] == username)
            return true;
    }
    return false;
}

bool checkPassword(const String &username,
                   const String &password,
                   String &role)
{
    JsonDocument doc;
    if (!loadUsers(doc))
        return false;

    for (JsonObject user : doc["users"].as<JsonArray>())
    {
        if (user["username"] == username)
        {
            if (user["password"] == password)
            {
                role = user["role"].as<String>();
                return true;
            }
            return false; // đúng user, sai password
        }
    }
    return false;
}

// ===== CRUD OPERATIONS =====

// Add user - Version 1: với errorMsg (giữ lại cho tương thích)
bool addUser(const String &username,
             const String &password,
             const String &role,
             String &errorMsg)
{
    JsonDocument doc;
    if (!loadUsers(doc))
    {
        errorMsg = "Cannot load users file";
        return false;
    }

    JsonArray users = doc["users"].to<JsonArray>();

    // Check if username exists
    for (JsonObject user : users)
    {
        if (user["username"] == username)
        {
            errorMsg = "Username already exists";
            return false;
        }
    }

    // Add new user
    JsonObject newUser = users.add<JsonObject>();
    newUser["username"] = username;
    newUser["password"] = password;
    newUser["role"] = role;

    if (!saveUsers(doc))
    {
        errorMsg = "Failed to save users";
        return false;
    }

    return true;
}

// Add user - Version 2: không cần errorMsg (cho webserver)
bool addUser(const String &username,
             const String &password,
             const String &role)
{
    String errorMsg;
    return addUser(username, password, role, errorMsg);
}

// Delete user
bool deleteUser(const String &username)
{
    JsonDocument doc;
    if (!loadUsers(doc))
        return false;

    JsonArray users = doc["users"].as<JsonArray>();

    // Count admin users
    int adminCount = 0;
    for (JsonObject u : users)
    {
        if (u["role"] == "admin")
            adminCount++;
    }

    // Find and delete user
    for (size_t i = 0; i < users.size(); i++)
    {
        if (users[i]["username"] == username)
        {
            // Prevent deleting last admin
            if (users[i]["role"] == "admin" && adminCount <= 1)
            {
                return false;
            }

            users.remove(i);
            return saveUsers(doc);
        }
    }
    return false;
}

// Update user password
bool updateUserPassword(const String &username, const String &newPassword)
{
    JsonDocument doc;
    if (!loadUsers(doc))
        return false;

    JsonArray users = doc["users"].as<JsonArray>();

    // Find user and update password
    for (JsonObject user : users)
    {
        if (user["username"] == username)
        {
            user["password"] = newPassword;
            return saveUsers(doc);
        }
    }
    return false;
}

// Update user role
bool updateUserRole(const String &username, const String &newRole)
{
    JsonDocument doc;
    if (!loadUsers(doc))
        return false;

    JsonArray users = doc["users"].as<JsonArray>();

    // Count admins before role change
    int adminCount = 0;
    for (JsonObject u : users)
    {
        if (u["role"] == "admin")
            adminCount++;
    }

    // Find user and update role
    for (JsonObject user : users)
    {
        if (user["username"] == username)
        {
            String currentRole = user["role"].as<String>();
            
            // Prevent removing last admin
            if (currentRole == "admin" && newRole != "admin" && adminCount <= 1)
            {
                return false;
            }

            user["role"] = newRole;
            return saveUsers(doc);
        }
    }
    return false;
}

// Get users list as JSON string
String getUsersListJson()
{
    JsonDocument doc;
    if (!loadUsers(doc))
        return "{\"users\":[]}";

    String output;
    serializeJson(doc, output);
    return output;
}

// Get single user info
bool getUserInfo(const String &username, String &role, String &password)
{
    JsonDocument doc;
    if (!loadUsers(doc))
        return false;

    for (JsonObject user : doc["users"].as<JsonArray>())
    {
        if (user["username"] == username)
        {
            role = user["role"].as<String>();
            password = user["password"].as<String>();
            return true;
        }
    }
    return false;
}

// Count total users
int getUserCount()
{
    JsonDocument doc;
    if (!loadUsers(doc))
        return 0;

    return doc["users"].as<JsonArray>().size();
}

// Count users by role
int getUserCountByRole(const String &role)
{
    JsonDocument doc;
    if (!loadUsers(doc))
        return 0;

    int count = 0;
    for (JsonObject user : doc["users"].as<JsonArray>())
    {
        if (user["role"] == role)
            count++;
    }
    return count;
}

// ===== INITIALIZATION =====
void initializeDefaultAdmin()
{
    File file = LittleFS.open(USERS_FILE, "r");
    
    // Create default admin if file doesn't exist or is empty
    if (!file || file.size() == 0)
    {
        if (file) file.close();

        JsonDocument doc;
        JsonArray users = doc["users"].to<JsonArray>();

        JsonObject admin = users.add<JsonObject>();
        admin["username"] = "admin";
        admin["password"] = "123";
        admin["role"] = "admin";

        saveUsers(doc);
        
        Serial.println("Default admin user created");
        Serial.println("Username: admin");
        Serial.println("Password: 123");
    }
    else
    {
        file.close();
        Serial.println("Users file loaded successfully");
    }
}

// Import users and REPLACE all existing users
bool importUsersReplaceAll(JsonArray importedUsers)
{
    JsonDocument doc;
    JsonArray users = doc["users"].to<JsonArray>();

    int adminCount = 0;

    for (JsonObject u : importedUsers)
    {
        String username = u["username"] | "";
        String password = u["password"] | "";
        String role     = u["role"]     | "user";

        if (username.length() == 0 || password.length() == 0)
            continue;

        if (role == "admin")
            adminCount++;

        JsonObject newUser = users.add<JsonObject>();
        newUser["username"] = username;
        newUser["password"] = password;
        newUser["role"]     = role;
    }

    // Safety: must have at least 1 admin
    if (adminCount == 0)
        return false;

    return saveUsers(doc);
}

#include "Global.hpp"
#include "FilesSystem/FilesManager.hpp"


bool LoadPreferences(Preferences& preferences, const std::string &filename)
{
    preferences.internal_playerDataFile = {};
    if (preferences.internal_playerDataFile.Load(filename))
    {
        FileObject *data = preferences.internal_playerDataFile.GetObject("playerData");
        preferences.internal_playerData = data;
        if (data)
        {
            preferences.player = {data->Get<int>("id"), data->GetRaw("name")};
            preferences.isHost = {data->Get<bool>("host")};
            preferences.lobbyId = -1;
        }
        return true;
    }
    return false;
}
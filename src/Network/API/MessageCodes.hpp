#pragma once
enum MessageCode
{
    Check = 0, // Make a ping to a server, returns ({code}|{bool})

    Raw = 1, // Sends/receives raw message to server, returns ({code}|{data})

    PlayerRegister = 2, // Sends info of new player stored at 'Saves/Player/PlayerData.txt' or using 'Preferences', sends
                        // ({code}|{playerId}|{playerName})
    PlayerUnregister = 3, // Sends request to remove player, sends ({code}|{playerId})

    PlayerData = 5,   // Sends/receives info of player, stored at 'Saves/Player/PlayerData.txt' or using 'Preferences', sends
                      // ({code}|{playerId}|{playerName})
    LobbiesData = 10, // Sends message to server requesting to get the lobbies list, sends ({code}), receives ({code}|{lobbiesData})

    LobbyCreate = 20, // Sends message to server with the lobby settings, sends ({code}|{playerId}|{lobbyName}|{lobbyMaxPlayerCount}),
                      // returns to host ({code}|{lobbyId})

    LobbyDelete = 21, // Sends message to server telling the lobby is deleted, sends ({code}|{playerId}|{lobbyId});
                      // returns to all other players in lobby ({code})

    LobbyJoin = 22, // Sends message to server requesting to join server, sends ({code}|{playerId}|{lobbyId}),
                    // returns ({code}|{bool})

    LobbyLeave = 23, // Sends/receives message to server to leave the lobby ({code}|{playerId})

    LobbyBan = 24, // Same as 'LeaveLobby' but added to blacklist in the server (cant join again)

    LobbyList = 25, // Sends message to obtain lobbies list data, sends ({code}), returns ({code}|{data}})

    LobbyChatSend = 26, // Sends message in lobby chat, sends ({code}|{playerId}|{lobbyId}|{chat}), returns to all player in
                        // lobby (including the sender) the same message but with code = LobbyChatReceive

    LobbyChatReceive = 27, // Receives a message from a player in the same lobby, receives ({code}|{playerId}|{chat})
    LobbySettings = 28,    // Receives the lobby settings, receives ({code}|{circuitStyle}|{circuitLaps}|{circuitSize})
    LobbyStartGame = 29,   // Host requests to start the game, sends ({code}|{playerId}|{lobbyId})
    LobbyFinnishGame = 30, // Host requests to start the game, sends ({code}|{playerId}|{lobbyId})

    PlayerStateSend = 40, // Sends info of player (pos, rot, ...), sends ({code}|{playerId}|{lobbyId}|{data});
};
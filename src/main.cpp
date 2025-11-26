#include <sstream>
#include <iostream>


enum class PLAYER_TYPE
{
    NONE,
    HUMAN,
    BOT
};


namespace DefaultGameDescription {

constexpr uint16_t numberOfConnectedTokensToWin = 4;
constexpr uint16_t boardColumns = 7;
constexpr uint16_t boardRows = 6;
std::vector<PLAYER_TYPE> players = {PLAYER_TYPE::HUMAN, PLAYER_TYPE::HUMAN}; 

};




typedef uint16_t BoardColumnId;
typedef uint16_t BoardRowId;




namespace UserInputUtils {

std::string consoleInputContainer;

bool userWantsToQuitProgram()
{
    static bool userHasAlreadyRequestedProgramQuit;
    userHasAlreadyRequestedProgramQuit = userHasAlreadyRequestedProgramQuit or (std::strcmp(consoleInputContainer.c_str(), "quit") == 0);
    return userHasAlreadyRequestedProgramQuit;
}


uint16_t requestIntegerInput()
{
    int returnNumber;
    if (userWantsToQuitProgram()) {
        return 0;
    }
    while (true) {
        std::stringstream stringToNumberConverter;
        std::cout << "\n>> ";
        std::cin >> consoleInputContainer; 
        if (userWantsToQuitProgram()) {
            break;
        }
        stringToNumberConverter << consoleInputContainer;
        stringToNumberConverter >> returnNumber;
        if (stringToNumberConverter.fail()) {
            std::cerr << "\nError: The provided input is not an integer: ";
        } else {
            break;
        }
    }
    return static_cast<uint16_t>(returnNumber);
}


void clearConsoleOutput()
{
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

};




class Board
{
public:
    void placeTokenAtColumn(const char token, BoardColumnId columnId)
    {
        if (columnId >= _numberOfColumns) {
            std::cerr << "Error: Trying to place token in column '" << columnId << "' that does not exist!\n";
            return;
        }
        std::vector<char>* pColumn = &(_listOf_columnsContaining_playerTokens[columnId]);
        pColumn->push_back(token);
    }

    void outputBoard()
    {
        for (const auto& column : _listOf_columnsContaining_playerTokens) {
            for (const char& playerToken : column) {
                std::cout << playerToken;
            }
            std::cout << "\n";
        }
    }

public:
    void setColumns(uint16_t numberOfColumns)
    {
        _numberOfColumns = numberOfColumns;
    }

    void setRows(uint16_t numberOfRows)
    {
        for (int16_t i = 0; i < (numberOfRows - _numberOfRows); i++) {
            _listOf_columnsContaining_playerTokens.emplace_back();
        }
        _numberOfRows = numberOfRows;
    }

public:
    const uint16_t numberOfColumns()
    {
        return _numberOfColumns;
    }

    const uint16_t numberOfRows()
    {
        return _numberOfRows;
    }

private:
    std::vector<std::vector<char>> _listOf_columnsContaining_playerTokens;
    uint16_t _numberOfColumns = DefaultGameDescription::boardColumns;
    uint16_t _numberOfRows = DefaultGameDescription::boardRows;
};




uint8_t numberOfPlayers = 0;

class Player
{
public:
    Player(Board* pBoard)
    : _pBoard(pBoard), _playerType(PLAYER_TYPE::NONE)
    {
        _playerToken += ++numberOfPlayers;
    }

    virtual void makeMove()
    {
        _pBoard->placeTokenAtColumn(_playerToken, BoardColumnId(0)); // The default player instance always places their token at column 0.
    };

    const PLAYER_TYPE playerType()
    {
        return _playerType;
    }

protected:
    Board* _pBoard;
    char _playerToken = ' ';
    PLAYER_TYPE _playerType;
};


class PlayerHuman : public Player
{
public:
    PlayerHuman(Board* pBoard)
    : Player(pBoard)
    {
        _playerType = PLAYER_TYPE::HUMAN;
    }

    void makeMove() override {
        BoardColumnId columnId = UserInputUtils::requestIntegerInput();
        while (columnId >= _pBoard->numberOfColumns() or columnId == 0) {
            std::cout << "Error: The column number must be in the range of [0 to " << _pBoard->numberOfColumns() << "]!\n";
            columnId = UserInputUtils::requestIntegerInput();
        }
        _pBoard->placeTokenAtColumn(_playerToken, columnId);
    }
};


class PlayerBot : public Player
{
public:
    PlayerBot(Board* pBoard)
    : Player(pBoard)
    {
        _playerType = PLAYER_TYPE::BOT;
    }
};




class GameDescription
{
public:
   GameDescription()
   {
        for (const auto& playerType : DefaultGameDescription::players) {
            Player* pNewPlayer;
            switch (playerType) {
                case (PLAYER_TYPE::HUMAN):
                    pNewPlayer = new PlayerHuman(&_board);
                    break;
                case (PLAYER_TYPE::BOT):
                    pNewPlayer = new PlayerBot(&_board);
                    break;
                default:
                    break;
            }
            _addPlayer(pNewPlayer);
        }
   }

    ~GameDescription()
    {
        _clearPlayerList();
    }

    void outputGameDescription()
    {
        std::cout << "Current Ruleset" << "\n";
        std::cout << "\tTo win, you must connect: " << _numberOfConnectedTokensToWin << "\n";
        std::cout << "\tBoard Dimensions: " << _board.numberOfColumns() << " x " << _board.numberOfRows() << "\n";
        std::cout << "\tPlayer List: ";
        size_t i = 0;
        for (const auto& player : _listOf_pPlayers) {
            switch (player->playerType()) {
                case (PLAYER_TYPE::HUMAN):
                    std::cout << 'H';
                    break;
                case (PLAYER_TYPE::BOT):
                    std::cout << 'B';
                    break;
                case (PLAYER_TYPE::NONE):
                    std::cout << 'I';
                    break;
                default:
                    break;
            }
            i++;
            if (i < _listOf_pPlayers.size()) {
                std::cout << " vs ";
            }
        }
        std::cout << "\n";
    }

    void queryUserToEditGameDescription() {
        _clearPlayerList();
        std::cout << "\n\nHow many tokens must you connect to win?: ";
        _numberOfConnectedTokensToWin = UserInputUtils::requestIntegerInput();
        if (UserInputUtils::userWantsToQuitProgram()) { return; }

        std::cout << "\n\nHow many columns in the game board?: ";
        uint16_t boardColumns = UserInputUtils::requestIntegerInput();
        if (UserInputUtils::userWantsToQuitProgram()) { return; }
        std::cout << "\n\nHow many rows in the game board?: ";
        uint16_t boardRows = UserInputUtils::requestIntegerInput();
        if (UserInputUtils::userWantsToQuitProgram()) { return; }
        _board.setColumns(boardColumns);
        _board.setRows(boardRows);

        std::cout << "\n\nEnter a string of consecutive characters to indicate the players.\n";
        std::cout << "Character key:\n";
        std::cout << "\tH = Human\n\tB = Bot\n\tI = Idiot";
        std::cout << "For instance, if I wanted to have the first turn go to a human, second turn go to a human, and third turn go to a bot, I would input 'HHB': \n";
        // Ew. Very nested code. Womp Womp lil bro *wilted rose emoji*
        while (true) {
            std::cin >> UserInputUtils::consoleInputContainer;
            if (UserInputUtils::userWantsToQuitProgram()) { _clearPlayerList(); break;} 
            bool stringIsValid = true;
            for (const char& character : UserInputUtils::consoleInputContainer) {
                switch (character) {
                    case ('H'):
                        _addPlayer(new PlayerHuman(&_board));
                        break;
                    case ('B'):
                        _addPlayer(new PlayerBot(&_board));
                        break;
                    case ('I'):
                        _addPlayer(new Player(&_board));
                        break;
                    default:
                        stringIsValid = false;
                        break;
                }
            }
            if (!stringIsValid) {
                std::cerr << "Error: The string is not formatted correctly. Please refer to the character key above, and ensure each char is right next to each other (no whitespace).";
                _clearPlayerList();
                UserInputUtils::clearConsoleOutput();
            } else {
                break;
            }
        }
    };

private:
    void _addPlayer(Player* pPlayer)
    {
        _listOf_pPlayers.push_back(pPlayer);
    }

    void _clearPlayerList()
    {
        for (const auto& pPlayer : _listOf_pPlayers) {
            delete pPlayer;
        }
        _listOf_pPlayers.clear();
    }

private:
    Board _board;
    uint16_t _numberOfConnectedTokensToWin = DefaultGameDescription::numberOfConnectedTokensToWin;
    std::vector<Player*> _listOf_pPlayers;
};




class Game
{
public:
    Game(GameDescription* pGameDescription)
    : _pGameDescription(pGameDescription)
    {
        for (const PLAYER_TYPE& playerType : pGameDescription->listOf_playerTypes) {
            _addPlayerOfType(playerType);
        }
    }

    void start()
    {
           
    }

private:
    void _addPlayerOfType(PLAYER_TYPE playerType)
    {
        Player* pNewPlayer;
        switch (playerType) {
            case (PLAYER_TYPE::HUMAN):
                pNewPlayer = new PlayerHuman(_board);
                break;
            case (PLAYER_TYPE::BOT):
                pNewPlayer = new PlayerBot(_board);
                break;
            default:
                pNewPlayer = new Player(_board);
                break;
        }
        _listOf_pPlayers.push_back(pNewPlayer);
    }

private:
    Board _board;
    GameDescription* _pGameDescription;
    std::vector<Player*> _listOf_pPlayers;
    
};




int main(int argc, char* argv[])
{
    UserInputUtils::clearConsoleOutput();
    GameDescription gameDesc;
    gameDesc.queryUserToEditGameDescription();
    if (!UserInputUtils::userWantsToQuitProgram()) {
        UserInputUtils::clearConsoleOutput();
        gameDesc.outputGameDescription();
    }
    while (UserInputUtils::userWantsToQuitProgram()) {
        
    }
    return 0;
}

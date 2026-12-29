//////////////////////////////////////////////////////////////////////////
//  CSEventMatch.h
//////////////////////////////////////////////////////////////////////////
#ifndef __CSEVENT_MATCH_H__
#define __CSEVENT_MATCH_H__

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "GameLogic/Events/DevilSquareState.h"
#include "Network/Server/WSclient.h"

using MatchClock = std::chrono::steady_clock;

// One text of an event's result box, in its font (or the one left set) and colour. A box width
// and height shrink it like the original's RenderText(x, y, text, boxWidth, boxHeight).
struct MatchResultCell
{
    enum class Font
    {
        Unchanged,
        Normal,
        Bold,
    };

    std::wstring text;
    int boxWidth = 0;
    int boxHeight = 0;
    Font font = Font::Unchanged;
    DWORD color = 0; // RGBA()
};

// One line of an event's result box: what it is (the box's theme spaces and places it by that,
// "message", "reward", "header", "row", "my-info" or "my-row") and its text, or a ranking table
// row's columns.
struct MatchResultLine
{
    const char* role = "message";
    std::vector<MatchResultCell> cells;
};

// The same result as data, for a theme that lays the box out itself: every text is ready to show.
struct MatchResultSummary
{
    struct Stat
    {
        std::wstring label;
        std::wstring value;
    };
    // A ranking table's row.
    struct Row
    {
        int place = 0;
        std::wstring name;
        std::wstring score;
        std::wstring experience;
        std::wstring zen;
        bool mine = false;
    };

    std::wstring title;   // the event's name
    std::wstring heading; // the outcome, or the congratulation
    std::wstring text;
    int place = 0; // the hero's place in the ranking; 0: an event without one
    bool success = true;
    std::vector<Stat> stats; // the hero's own numbers
    std::vector<Row> rows;
};

// A number of a result with its thousands separated, as the inventory writes Zen.
std::wstring FormatMatchNumber(DWORD value);

class CSBaseMatch
{
protected:
    std::uint8_t m_byMatchEventType;
    MATCH_TYPE  m_iMatchCountDownType;
    MatchClock::time_point m_matchCountDownStart;
    std::uint8_t m_byMatchType;
    int         m_iMatchTimeMax;
    int         m_iMatchTime;

    int         m_iMaxKillMonster;
    int         m_iKillMonster;

    int         m_iNumResult;
    int         m_iMyResult;
    MatchResult m_MatchResult[11];

    bool    getEqualMonster(int addV);


public:
    CSBaseMatch()
        : m_byMatchEventType(0)
        , m_iMatchCountDownType(TYPE_MATCH_NONE)
        , m_matchCountDownStart(MatchClock::time_point{})
        , m_byMatchType(0)
        , m_iMatchTimeMax(-1)
        , m_iMatchTime(-1)
        , m_iMaxKillMonster(-1)
        , m_iKillMonster(-1)
        , m_iNumResult(0)
        , m_iMyResult(0)
        , m_MatchResult{}
    {
    }
    virtual ~CSBaseMatch() {};

    void    clearMatchInfo(void);
    std::uint8_t GetMatchEventType(void) { return m_byMatchEventType; }

    std::uint8_t GetMatchType() { return m_byMatchType; }
    int		GetMatchTime() { return m_iMatchTime; }
    int		GetMatchMaxTime() { return m_iMatchTimeMax; };
    int		GetNumMustKillMonster() { return m_iMaxKillMonster; }
    int		GetNumKillMonster() { return m_iKillMonster; }

    void    StartMatchCountDown(int iType);
    void    SetMatchInfo(std::uint8_t byType, int iMaxTime, int iTime, int iMaxMonster = 0, int iKillMonster = 0);

    // The entry countdown's line while one runs (30 seconds from StartMatchCountDown()), else empty.
    std::wstring CountdownText(void);
    virtual void    RenderMatchTimes(void) = 0;

    virtual void    SetMatchGameCommand(const LPPRECEIVE_MATCH_GAME_STATE data) = 0;
    virtual void    SetMatchResult(const int iNumDevilRank, const int iMyRank, const MatchResult* pMatchResult, const int Success = false) = 0;
    // The texts of the event's result box (none for an event without one).
    virtual void CollectMatchResult(std::vector<MatchResultLine>& lines) const {}
    virtual MatchResultSummary SummarizeMatchResult() const { return {}; }
};

class CSDevilSquareMatch : public CSBaseMatch
{
private:
    GameLogic::DevilSquare::State m_state; // no time remaining until the server sent one

public:
    CSDevilSquareMatch() {};
    virtual ~CSDevilSquareMatch() {};

    void SetState(const GameLogic::DevilSquare::State& state) { m_state = state; }

    virtual void    RenderMatchTimes(void);

    virtual void    SetMatchGameCommand(const LPPRECEIVE_MATCH_GAME_STATE data);
    virtual void    SetMatchResult(const int iNumDevilRank, const int iMyRank, const MatchResult* pMatchResult, const int Success = false);
    virtual void CollectMatchResult(std::vector<MatchResultLine>& lines) const;
    virtual MatchResultSummary SummarizeMatchResult() const;
};

class CCursedTempleMatch : public CSBaseMatch
{
private:

public:
    CCursedTempleMatch() {};
    virtual ~CCursedTempleMatch() {};

    virtual void    RenderMatchTimes(void);

    virtual void    SetMatchGameCommand(const LPPRECEIVE_MATCH_GAME_STATE data);
    virtual void    SetMatchResult(const int iNumDevilRank, const int iMyRank, const MatchResult* pMatchResult, const int Success = false);
};

class CDoppelGangerMatch : public CSBaseMatch
{
private:

public:
    CDoppelGangerMatch() {};
    virtual ~CDoppelGangerMatch() {};

    virtual void    RenderMatchTimes(void) {}

    virtual void    SetMatchGameCommand(const LPPRECEIVE_MATCH_GAME_STATE data) {}
    virtual void    SetMatchResult(const int iNumDevilRank, const int iMyRank, const MatchResult* pMatchResult, const int Success = false) {}
};

#endif// __CSEVENT_MATCH_H__

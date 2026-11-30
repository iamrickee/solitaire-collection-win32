#include "Yukon.h"
#include "RussianSolitaire.h"
#include "../core/Deck.h"
#include <algorithm>

namespace {
// Standard (Windows Klondike) scoring.
constexpr int kToFoundation = 10;
constexpr int kTurnOver = 5;
constexpr int kFoundationToColumn = -15;
}

Yukon::Yukon(Settings& settings) : Game(settings) {
    piles_.resize(kColumn0 + 7);
    for (int i = 0; i < 4; ++i) piles_[kFoundation0 + i].kind = PileKind::Foundation;
    for (int i = 0; i < 7; ++i) {
        piles_[kColumn0 + i].kind = PileKind::Tableau;
        piles_[kColumn0 + i].fan = Fan::Down;
    }
}

void Yukon::Layout(const RECT& area, int cardW, int cardH, int unit) {
    const int gap = Art::kGap * unit;
    const int totalW = 7 * cardW + 6 * gap;
    const int left = area.left + std::max(gap, (int(area.right - area.left) - totalW) / 2);
    const int top = area.top + gap;
    const int tabTop = top + cardH + 3 * gap;

    for (Pile& p : piles_) {
        p.cardW = cardW;
        p.cardH = cardH;
        p.offFaceDown = Art::kFanDown * unit;
        p.offFaceUp = Art::kFanUp * unit;
        p.maxExtent = 0;
    }
    auto colX = [&](int c) { return left + c * (cardW + gap); };
    // Foundations where Klondike has them.
    for (int i = 0; i < 4; ++i) {
        piles_[kFoundation0 + i].x = colX(3 + i);
        piles_[kFoundation0 + i].y = top;
    }
    for (int i = 0; i < 7; ++i) {
        Pile& p = piles_[kColumn0 + i];
        p.x = colX(i);
        p.y = tabTop;
        p.maxExtent = std::max(cardH, int(area.bottom) - tabTop - gap);
    }
}

void Yukon::Deal(uint32_t seed) {
    Deck deck;
    deck.Shuffle(seed);
    piles_[kColumn0].cards.push_back(deck.Draw(true));
    for (int col = 1; col < 7; ++col)
        for (int row = 0; row < col + 5; ++row)
            piles_[kColumn0 + col].cards.push_back(deck.Draw(row >= col));
}

bool Yukon::CanPickUp(int pile, int index) const {
    const Pile& p = piles_[pile];
    if (index < 0 || index >= p.Count() || !p.cards[index].faceUp) return false;
    // Any face-up card in a column takes the cards on top of it along.
    return p.kind == PileKind::Tableau || index == p.Count() - 1;
}

bool Yukon::CanDrop(int from, int index, int to) const {
    if (!CanPickUp(from, index)) return false;
    const Card& moving = piles_[from].cards[index];
    const int count = piles_[from].Count() - index;
    const Pile& dst = piles_[to];
    switch (dst.kind) {
    case PileKind::Foundation:
        if (count != 1) return false;
        if (dst.Empty()) return moving.rank == kAce;
        return dst.Top().suit == moving.suit && moving.rank == dst.Top().rank + 1;
    case PileKind::Tableau:
        if (dst.Empty()) return moving.rank == kKing;
        return dst.Top().faceUp && Builds(moving, dst.Top()) && moving.rank + 1 == dst.Top().rank;
    default:
        return false;
    }
}

void Yukon::OnMoved(int from, int to, int count) {
    (void)count;
    const PileKind fk = piles_[from].kind, tk = piles_[to].kind;
    if (tk == PileKind::Foundation && fk != PileKind::Foundation) score_ += kToFoundation;
    else if (fk == PileKind::Foundation && tk == PileKind::Tableau) score_ = std::max(0, score_ + kFoundationToColumn);

    // Turn over the card a column move exposed.
    Pile& src = piles_[from];
    if (fk == PileKind::Tableau && !src.Empty() && !src.Top().faceUp) {
        src.Top().faceUp = true;
        score_ += kTurnOver;
    }
}

bool Yukon::IsWon() const {
    for (int i = 0; i < 4; ++i)
        if (piles_[kFoundation0 + i].Count() != 13) return false;
    return true;
}

// Finish by itself only once the game is decided: every card face up and
// every column running downward. Then each card above another is lower, the
// lowest card left is always on top of a column and fits its foundation, and
// no order of foundation plays can go wrong. (All face up isn't enough here:
// an out-of-order column may still need a card as a place to move onto.)
bool Yukon::CanAutoComplete() const {
    for (int i = 0; i < 7; ++i) {
        const auto& cards = piles_[kColumn0 + i].cards;
        for (size_t k = 0; k < cards.size(); ++k) {
            if (!cards[k].faceUp) return false;
            if (k > 0 && cards[k].rank >= cards[k - 1].rank) return false;
        }
    }
    return !IsWon();
}

std::wstring Yukon::SlotHint(int pile) const {
    return piles_[pile].kind == PileKind::Foundation ? L"A" : std::wstring{};
}

std::wstring Yukon::Rules() const {
    return L"Goal: move all 52 cards to the four foundations, building each up in one suit from Ace to King.\n\n"
           L"Layout: Klondike's columns with no deck: every card is dealt. The first column has one card; each of the others has face-down cards topped by five face-up ones.\n\n"
           L"• Build down in alternating colors.\n"
           L"• Any face-up card can move with everything on top of it, in order or not, as long as the card you move fits where it lands.\n"
           L"• Only a King goes into an empty column.\n"
           L"• A face-down card turns over when it is uncovered.\n\n"
           L"Score: as in Klondike: +10 per card to a foundation, +5 for turning a card over, −15 for taking a card back off a foundation.";
}

std::wstring RussianSolitaire::Rules() const {
    return L"Goal: move all 52 cards to the four foundations, building each up in one suit from Ace to King.\n\n"
           L"Layout: the same as Yukon. The first column has one card; each of the others has face-down cards topped by five face-up ones.\n\n"
           L"• Build down in suit, where Yukon builds in alternating colors. This makes it much harder.\n"
           L"• Any face-up card can move with everything on top of it, in order or not, as long as the card you move fits where it lands.\n"
           L"• Only a King goes into an empty column.\n"
           L"• A face-down card turns over when it is uncovered.\n\n"
           L"Score: as in Klondike: +10 per card to a foundation, +5 for turning a card over, −15 for taking a card back off a foundation.";
}

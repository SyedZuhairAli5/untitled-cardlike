#include "raylib.h"
#include "rlgl.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
using namespace std;

// The UI is laid out in 1280x720 design space and scaled up to fill the window.
const int DESIGN_WIDTH = 1280;
const int DESIGN_HEIGHT = 720;
const int SCREEN_WIDTH = 1366;
const int SCREEN_HEIGHT = 768;
const float UI_SCALE_X = (float)SCREEN_WIDTH / DESIGN_WIDTH;
const float UI_SCALE_Y = (float)SCREEN_HEIGHT / DESIGN_HEIGHT;

// Mouse input is converted back into design space so buttons still line up.
Vector2 getUIMousePosition(){
    Vector2 raw = GetMousePosition();
    return {raw.x / UI_SCALE_X, raw.y / UI_SCALE_Y};
}

// Side tab and the reference panel it opens (in design coordinates).
const Rectangle GUIDE_TAB = {1230, 300, 50, 120};
const Rectangle HAND_GUIDE_PANEL = {850, 70, 420, 580};


//ENUMS AND STRUCTS
enum Suit{
    NONE,
    HEARTS,
    DIAMONDS,
    SPADES,
    CLUBS
};

enum CombatantType{
    PLAYER,
    ENEMY
};

enum PokerHandType{
    HIGH_CARD,
    PAIR,
    TWO_PAIR,
    THREE_OF_A_KIND,
    STRAIGHT,
    FLUSH,
    FULL_HOUSE,
    FOUR_OF_A_KIND,
    STRAIGHT_FLUSH
};

enum BattleState{
    PLAYER_TURN,
    PLAYER_SHOW,
    ENEMY_SHOW,
    PLAYER_WON,
    PLAYER_LOST
};

enum GameState{
    MAIN_MENU,
    BATTLE,
    SHOP,
    RUN_WON,
    RUN_LOST
};

struct Card{
    int rank;  //2-10 normal number ranks |11, 12, 13 are the jack, queen and king| 14 = ace
    Suit suit;

    Card(int r = 0, Suit s = NONE):rank(r), suit(s){}  //default and parameterized constructor

    void displayCard(){
        cout << "Rank = " << rank << "| Suit = ";
        switch(suit){
            case HEARTS: cout << "HEARTS" << endl; break;
            case DIAMONDS: cout << "DIAMONDS" << endl; break;
            case SPADES: cout << "SPADES" << endl; break;
            case CLUBS: cout << "CLUBS" << endl; break;
            default: break;
        }
    }
};

struct HandResult{
    PokerHandType pType;
    int mult;
    bool scoringCard[5];

    HandResult(): pType(HIGH_CARD), mult(1){
        for(int i=0; i<5; i++) scoringCard[i] = false;
    }
};

struct BestMove{  //for the enemy to play decent poker hands
    int indices[5]; //pos of the chosen cards in the enemy's hand
    int count;
    int damage;
    int mult;
    PokerHandType type;

    BestMove(): count(0), damage(0), mult(0), type(HIGH_CARD){
        for(int i=0; i<5; i++) indices[i] = -1;
    }

};

//CLASSES
class DrawPile{  //queue
    Card cards[52];
    int front, rear, count;

    public:
        DrawPile(): front(0), rear(-1), count(0){}

        void initialize(Card deck[]){
            front = 0;
            rear = 51;
            count = 52;

            for(int i=0; i<52; i++){
                cards[i] = deck[i];
            }
        }

        void enqueue(Card c){
            if(count == 52) return;
            rear = (rear + 1)%52;
            cards[rear] = c;
            count++;
        }

        Card dequeue(){
            if(count == 0)return Card(); //rank = 0, suit = NONE

            Card c = cards[front];
            front = (front + 1)%52;
            count--;
            return c; 
        }

        bool isEmpty(){return count == 0;}
        int getCount(){return count;}

        void displayDrawPile(){
            for(int i=0; i<count; i++){
                int index = (front+i)%52; //since we're dealing with a circular queue
                cards[index].displayCard();
            }
        }
};  

class DiscardPile{
    Card cards[52];
    int top;

    public:
        DiscardPile(): top(-1){}

        void push(Card c){
            if(top == 51) return;
            cards[++top] = c;
        }

        Card pop(){
            if(top == -1) return Card();
            return cards[top--];
        }

        bool isEmpty(){return top == -1;}
        int getCount(){return top+1;}
};

class Hand{
    Card hand[8];
    bool cardSelected[8];
    string name;
    int count;

    public:
        Hand(string n = " "): name(n), count(0){
            for(int i=0; i<8; i++){
                cardSelected[i] = false;
            }
        }

        void addCard(Card c){
            if(count == 8) return;
            hand[count] = c;
            cardSelected[count] = false;
            count++;
        }

        Card getCard(int index){  //like pop 
            if(index < 0 || index >= count) return Card();
            return hand[index];
        }

        void toggleSelection(int index){
            if(index < 0 || index >= count) return;

            if(cardSelected[index]) cardSelected[index] = false;
            else if(getSelectedCount() < 5) cardSelected[index] = true;
        }

        Card removeCard(int index){
            if(index < 0 || index >= count) return Card();
            Card temp = hand[index];

            for(int i=index; i<count-1; i++){
                hand[i] = hand[i+1];   //shift every card after the removed card one space back 
                cardSelected[i] = cardSelected[i+1];
            }
            count--;
            cardSelected[count] = false;
            return temp;
        }

        int getSelectedCards(Card selectedCards[]){
            int selectedCount = 0;

            for(int i=0; i<count; i++){
                if(cardSelected[i]){
                    selectedCards[selectedCount] = hand[i];
                    selectedCount++;
                }
            }

            return selectedCount;
        }        

        int getCount(){return count;}
        bool isEmpty(){return count == 0;}
        bool isFull(){return count == 8;}

        bool isSelected(int index){
            if(index < 0 || index >= count) return false;
            return cardSelected[index];
        }

        int getSelectedCount(){
            int total = 0;

            for(int i=0; i<count; i++){
                if(cardSelected[i]) total++;
            }

            return total;
        }

        void sortByRank(){
            for(int i=0; i<count; i++){
                for(int j=0; j<count-i-1; j++){
                    if(hand[j].rank < hand[j+1].rank){  //swap if rank is lower: descending order
                        Card temp = hand[j];
                        hand[j] = hand[j+1];
                        hand[j+1] = temp;

                        //swap selection flags as well
                        bool tempSelected = cardSelected[j];
                        cardSelected[j] = cardSelected[j+1];
                        cardSelected[j+1] = tempSelected; 
                    }
                }
            }
        }

        void sortBySuit(){
            for(int i=0; i<count; i++){
                for(int j=0; j<count-i-1; j++){
                    bool shouldSwap = false;

                    if(hand[j].suit < hand[j+1].suit) shouldSwap = true;
                    else if(hand[j].suit == hand[j+1].suit && hand[j].rank < hand[j+1].rank) shouldSwap = true;
                    
                    if(shouldSwap){
                        Card temp = hand[j];
                        hand[j] = hand[j+1];
                        hand[j+1] = temp;

                        //swap selection flags as well
                        bool tempSelected = cardSelected[j];
                        cardSelected[j] = cardSelected[j+1];
                        cardSelected[j+1] = tempSelected; 
                    }
                }
            }
        }

        void displayHand(){
            cout << name << "'s Hand\n-----------------\n";
            for(int i=0; i<count; i++){
                hand[i].displayCard(); 
            }
        }
};

class Combatant{
    DrawPile drawPile;
    DiscardPile discPile;
    Hand hand;
    CombatantType ct;
    Card playedCards[5]; //where our cards get resolved
    int health, maxHealth, playedCount;
    int coins; 
    int bleedResist, bleedMeter;
    int burnResist, burnMeter;
    int shockResist, shockMeter, stunTurns;
    int heartUpgrade, diamondUpgrade, spadeUpgrade, clubsUpgrade;

    public:
        Combatant(CombatantType c, int h, int bR, int bnR, int sR); //constructor defined outside the class

        void drawTillFull();
        void playSelected();
        void enemyPlayRandom(int maxCards);
        void enemySmartPlay();

        void takeDamage(int dmg){
            health -= dmg;
            if(health < 0) health = 0;
        }

        //hearts: lifesteal
        void heal(int amnt){
            health += amnt;
            if(health >= maxHealth) health = maxHealth;
        }

        //diamonds: bleed
        void addBleed(int amount){
            if(bleedMeter < bleedResist) bleedMeter += amount;
        }

        void applyBleed(){
            int bleedDmg = 0;
            if(bleedMeter >= bleedResist) bleedDmg = maxHealth * 0.2;  //20% of max HP
            takeDamage(bleedDmg);
            bleedMeter = 0;
            bleedResist += 5;
        }

        //spades: burn
        void addBurn(int amount){
            if(burnMeter < burnResist) burnMeter += amount;
        }

        void applyBurn(){
            if(burnMeter >= burnResist){
                int burnDmg = maxHealth * 0.4;
                takeDamage(burnDmg);
                burnMeter = 0;
            }
        }

        //clubs: shock/paralysis
        void addShock(int amount){
            if(shockMeter < shockResist) shockMeter += amount;
        }

        void applyShock(){
            if(shockMeter >= shockResist){
                stunTurns = 1;
                shockMeter = 0;
            }
        }

        void discardPlayed(){
            for(int i=0; i<playedCount; i++){
                discPile.push(playedCards[i]);
            }

            playedCount = 0;
        }

        //getters
        Hand& getHand(){return hand;}
        DrawPile& getDP(){return drawPile;}
        DiscardPile& getDiscard(){return discPile;}
        int getHealth(){return health;}
        int getMaxHealth(){return maxHealth;}
        CombatantType getType(){return ct;}
        int getPlayedCount(){return playedCount;}
        int getBleedMeter(){return bleedMeter;}
        int getBleedResist(){return bleedResist;}
        int getBurnMeter(){ return burnMeter; }
        int getBurnResist(){ return burnResist; }
        int getShockMeter(){ return shockMeter; }
        int getShockResist(){ return shockResist; }
        int getStunTurns(){ return stunTurns; }  // read-only, used only for the status badge

        //upgrade getterss
        int getHeartUpgrade(){return heartUpgrade;}
        int getDiamondUpgrade(){return diamondUpgrade;}
        int getSpadeUpgrade(){return spadeUpgrade;}
        int getClubsUpgrade(){return clubsUpgrade;}

        //purchasing upgrade
        void upgradeHearts(){heartUpgrade++;}
        void upgradeDiamonds(){diamondUpgrade++;}
        void upgradeSpades(){spadeUpgrade++;}
        void upgradeClubs(){clubsUpgrade++;}

        //coin getters and setters and shop 
        int getCoins(){return coins;}
        void addCoins(int amount){coins += amount;}

        bool spendCoins(int amount){
            if(coins < amount)return false;
            coins -= amount;
            return true;
        }

        bool purchaseUpgrade(Suit suit){
            if(!spendCoins(5)) return false;

            switch(suit){
                case HEARTS: upgradeHearts(); break;
                case DIAMONDS: upgradeDiamonds(); break;
                case SPADES: upgradeSpades(); break;
                case CLUBS: upgradeClubs(); break;
                default:
                    addCoins(5);
                    return false;
            }
            return true;
        }

        //for the played card area thingy
        void discardSelected(){
            for(int i=hand.getCount()-1; i>=0; i--){
                if(hand.isSelected(i)) discPile.push(hand.removeCard(i));
            }
            drawTillFull();
        }

        //refresh the player after a battle
        void refreshPlayer(){
            maxHealth += 50;
            health = maxHealth;
            bleedMeter = 0;
            burnMeter = 0;
            shockMeter = 0;
        }

        bool skipTurn(){
            if(stunTurns > 0){
                stunTurns--;
                return true;
            }
            return false;
        }

        Card getPlayedCard(int index){
            if(index < 0 || index >=playedCount) return Card(); //return a NULL card
            return playedCards[index];  
        }

        string getCombatantName(){
            if(ct == PLAYER) return "PLAYER";
            return "ENEMY";
        }
};

//HELPER FUNCTIONS
void createDeck(Card deck[]){
    int index = 0;

    for(int suit = HEARTS; suit <= CLUBS; suit++){
        for(int rank = 2; rank <=14; rank++){
            deck[index++] = Card(rank, (Suit)suit); //(Suit)suit to convert suit(currently an int) into the Suit enum used for the card's constructor
        }
    }
}

void shuffleDeck(Card deck[], int size){ 
    for(int i=size-1; i>0; i--){  //going backwards
        int j  = rand()% (i+1);
        Card temp = deck[i];
        deck[i] = deck[j];
        deck[j] = temp;
    }
}

//constructor
Combatant::Combatant(CombatantType c, int h, int bR, int bnR, int sR): hand(c == PLAYER?"PLAYER":"ENEMY"), ct(c), health(h), maxHealth(h), playedCount(0), coins(0),bleedResist(bR),bleedMeter(0), burnResist(bnR), burnMeter(0), shockResist(sR), shockMeter(0), stunTurns(0), heartUpgrade(0), diamondUpgrade(0), spadeUpgrade(0), clubsUpgrade(0){
    Card deck[52];
    createDeck(deck);
    shuffleDeck(deck, 52);
    drawPile.initialize(deck);
}

void recycleDiscardPile(DrawPile &d, DiscardPile &discard){
    if(!d.isEmpty() || discard.isEmpty()) return;  //don't do anything if cards are still present in the DP OR if no cards in DISCARD

    Card temp[52];
    int count = 0;

    while(!discard.isEmpty()){
        temp[count++] = discard.pop();
    }

    shuffleDeck(temp, count);  //shuffle the temp card deck
    for(int i=0; i<count; i++){
        d.enqueue(temp[i]);
    }
}

void fillHandTill8(Hand &h, DrawPile &d, DiscardPile &discard){
    while(h.getCount() < 8){
        if(d.isEmpty()){
            if(discard.isEmpty()) break;
            recycleDiscardPile(d, discard);
        }

        h.addCard(d.dequeue());
    }
}

void Combatant::drawTillFull(){
    fillHandTill8(hand, drawPile, discPile);
}

string getRankName(int rank){
    switch(rank){
        case 11: return "J"; 
        case 12: return "Q";
        case 13: return "K";
        case 14: return "A";
        default: return to_string(rank);
    }
}

string getSuit(Suit suit){
    switch(suit){
        case HEARTS: return "HEARTS";
        case DIAMONDS: return "DIAMONDS";
        case SPADES: return "SPADES";
        case CLUBS: return "CLUBS";
        default: return "";
    }
}

// Defined with the UI helpers further down; declared here so input can use it too.
Rectangle getHandCardRect(Hand &h, int index);

void handlePlayerHandInput(Hand &h){
    if(h.getCount() == 0) return;

    Vector2 mousePos = getUIMousePosition();

    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        for(int i=0; i<h.getCount(); i++){
            // Same rectangle used for drawing, so hover/click areas always line up.
            Rectangle cardRect = getHandCardRect(h, i);
            if(CheckCollisionPointRec(mousePos, cardRect)){
                h.toggleSelection(i);
                break;
            }
        }
    }
}

void Combatant::enemyPlayRandom(int maxCards){
    int cardsToPlay = rand() % maxCards +1;

    while(playedCount < cardsToPlay && hand.getCount() > 0){
        int index = rand() % hand.getCount();
        playedCards[playedCount++] = hand.removeCard(index);
    }
}

HandResult evaluateHand(Card cards[], int count){
    HandResult result;
    if(count <=0) return result;

    //Finding how many times each card occurs
    int rankCount[15] = {0};
    int suitCount[5] = {0};
    for(int i=0; i<count; i++) rankCount[cards[i].rank]++;  //similar to count sort shenanigans
    for(int i=0; i<count; i++) suitCount[cards[i].suit]++;

    //HIGH CARD EVALUATION
    int highestIndex = 0;

    for(int i=0; i<count; i++){  //this loop checks for the highest ranking card
        if(cards[i].rank > cards[highestIndex].rank) highestIndex = i;   
    }
    result.scoringCard[highestIndex] = true; //the highest card found will score

    //STRAIGHT FLUSH EVALUATION
    int flushSuit = -1;
    bool isStraight = false;

    for(int suit=HEARTS; suit<=CLUBS; suit++){
        if(suitCount[suit] == 5){
            flushSuit = suit;
            break;
        }
    }

    for(int rank=2; rank<=10; rank++){  //till 10 so that no out of bounds issue
        if(rankCount[rank] > 0 && rankCount[rank+1] > 0 && rankCount[rank+2] > 0 && rankCount[rank+3] > 0 && rankCount[rank+4] > 0){
            isStraight = true;
            break;
        }
    }

    if(flushSuit != -1 && isStraight){
        result.pType = STRAIGHT_FLUSH;
        result.mult = 10;

        for(int i=0; i<count; i++) result.scoringCard[i] = true;
        return result;
    }

    //FULL HOUSE EVALUATION
    int threeRank = -1;
    int pairRank = -1;

    for(int rank=2; rank<=14; rank++){
        if(rankCount[rank] == 3) threeRank = rank;
        if(rankCount[rank] == 2) pairRank = rank;
    }

    if(threeRank != -1 && pairRank != -1){
        result.pType = FULL_HOUSE;
        result.mult = 6;

        for(int i=0; i<count; i++) result.scoringCard[i] = true;
        return result;
    }

    //FLUSH EVALUATION
    flushSuit = -1;

    for(int suit=HEARTS; suit<=CLUBS; suit++){
        if(suitCount[suit] == 5){
            flushSuit = suit;
            break;
        }
    }

    if(flushSuit != -1){
        result.pType = FLUSH;
        result.mult = 5;

        for(int i=0; i<count; i++) result.scoringCard[i] = true;
        return result;
    }

    //STRAIGHT EVALUATION
    isStraight = false;

    for(int rank=2; rank<=10; rank++){  //till 10 so that no out of bounds issue
        if(rankCount[rank] > 0 && rankCount[rank+1] > 0 && rankCount[rank+2] > 0 && rankCount[rank+3] > 0 && rankCount[rank+4] > 0){
            isStraight = true;
            break;
        }
    }

    if(isStraight){
        result.pType = STRAIGHT;
        result.mult = 5;

        for(int i=0; i<count; i++) result.scoringCard[i] = true;  //we don't need to do the settings all false thing here since ALL 5 CARDS SCORE
        return result;
    }

    //FOUR OF A KIND EVALUATION
    int fourRank = -1;

    for(int rank=2; rank<=14; rank++){
        if(rankCount[rank] == 4) fourRank = rank;
    }

    if(fourRank != -1){
        result.pType = FOUR_OF_A_KIND;
        result.mult = 8;

        for(int i=0; i<5; i++) result.scoringCard[i] = false;  //undoing any previously scored cards when detecting prev hand possibilities
        for(int i=0; i<count; i++){
            if(cards[i].rank == fourRank) result.scoringCard[i] = true;
        }

        return result;
    }

    //THREE OF A KIND EVALUATION
    threeRank = -1;

    for(int rank=2; rank<=14; rank++){
        if(rankCount[rank] == 3) threeRank = rank;
    }

    if(threeRank != -1){
        result.pType = THREE_OF_A_KIND;
        result.mult = 4;

        for(int i=0; i<5; i++) result.scoringCard[i] = false;  //undoing any previously scored cards when detecting prev hand possibilities
        for(int i=0; i<count; i++){
            if(cards[i].rank == threeRank) result.scoringCard[i] = true;
        }

        return result;
    }

    //TWO PAIR EVALUATION
    int pairRanks[2] = {-1, -1};
    int pairCount = 0;

    for(int rank=2; rank<=14; rank++){
        if(rankCount[rank] == 2){
            pairRanks[pairCount] = rank;
            pairCount++;
        }
    }

    if(pairCount == 2){
        result.pType = TWO_PAIR;
        result.mult = 3;

        for(int i=0; i<5; i++) result.scoringCard[i] = false;
        for(int i=0; i<count; i++){
            if(cards[i].rank == pairRanks[0] || cards[i].rank == pairRanks[1]) result.scoringCard[i] = true;
        }

        return result;
    }

    //PAIR EVALUATION
    pairRank = -1;  //rank of the card that is a pair (2, 3, 4... A which is 14 for now)
    for(int rank=2; rank<=14; rank++){  //check possible match for each card
        if(rankCount[rank] == 2) pairRank = rank;
    }

    if(pairRank != -1){
        result.pType = PAIR;
        result.mult = 2;

        for(int i=0; i<5; i++) result.scoringCard[i] = false;
        for(int i=0; i<count; i++){
                if(cards[i].rank == pairRank) result.scoringCard[i] = true;
        }
    }
    return result;
}

int calcDamage(Card cards[], int count, HandResult result){
    int baseDmg = 0;

    for(int i=0; i<count; i++){
        if(result.scoringCard[i]) baseDmg +=cards[i].rank;
    }

    return baseDmg * result.mult;
}

//CARD SUIT EFFECTS!!!!!
void calcHeartsHealing(Card cards[], int count, HandResult result, Combatant &attacker){
    int healing = 0;

    for(int i=0; i<count; i++){
        if(result.scoringCard[i] && cards[i].suit == HEARTS) healing += cards[i].rank;
    }

    if(healing == 0) return;
    healing *= result.mult;
    healing /= 2;
    healing += healing * attacker.getHeartUpgrade()/4;

    attacker.heal(healing);
    cout << "HEARTS LIFESTEAL ACTIVATED!" << endl;
    cout << attacker.getCombatantName() << " HEALED: " << healing << " HP" << endl;
    cout << attacker.getCombatantName() << " HP: " << attacker.getHealth() << "/" << attacker.getMaxHealth() << endl;
}

void calcDiamondsBleed(Card cards[], int count, HandResult result, Combatant &attacker, Combatant &target){
    for(int i=0; i<count; i++){
        if(result.scoringCard[i] && cards[i].suit == DIAMONDS){
            int amount = cards[i].rank;
            amount += amount * attacker.getDiamondUpgrade()/4;
            target.addBleed(amount);
        }
    }

    if(target.getBleedMeter() < target.getBleedResist()) return;
    target.applyBleed();
    cout << "DIAMONDS BLEED ACTIVATED!" << endl;
    cout << target.getCombatantName() << " HP: " << target.getHealth() << "/" << target.getMaxHealth() << endl;
}

void calcSpadeBurn(Card cards[], int count, HandResult result, Combatant &attacker, Combatant &target){  //basically a stronger version of bleed but harder to proc
    for(int i=0; i<count; i++){
        if(result.scoringCard[i] && cards[i].suit == SPADES){
            int amount = cards[i].rank;
            amount += amount * attacker.getSpadeUpgrade()/4;
            target.addBurn(amount);
        }
    }

    if(target.getBurnMeter() < target.getBurnResist()) return;
    target.applyBurn();
    cout << "SPADES BURN ACTIVATED!" << endl;
    cout << target.getCombatantName() << " HP: " << target.getHealth() << "/" << target.getMaxHealth() << endl;
}

void calcClubsShock(Card cards[], int count, HandResult result, Combatant &attacker, Combatant &target){
    for(int i=0; i<count; i++){
        if(result.scoringCard[i] && cards[i].suit == CLUBS){
            int amount = cards[i].rank;
            amount += amount * attacker.getClubsUpgrade()/4;
            target.addShock(amount);
        }
    }

    if(target.getShockMeter() < target.getShockResist()) return;
    target.applyShock();
    cout << "CLUBS PARALYSIS ACTIVATED!" << endl;
    cout << target.getCombatantName() << " HAS BEEN STUNNED!" << endl;
}

string getHandTypeName(PokerHandType type){
    switch(type){
        case HIGH_CARD: return "HIGH CARD";
        case PAIR: return "PAIR";
        case TWO_PAIR: return "TWO PAIR";
        case THREE_OF_A_KIND: return "THREE OF A KIND";
        case STRAIGHT: return "STRAIGHT";
        case FLUSH: return "FLUSH";
        case FULL_HOUSE: return "FULL HOUSE";
        case FOUR_OF_A_KIND: return "FOUR OF A KIND";
        case STRAIGHT_FLUSH: return "STRAIGHT FLUSH";
        default: return "";
    }
}

// ---------------------------------------------------------------------------
// UI THEME + REUSABLE DRAWING HELPERS
// Everything here is drawn with raylib primitives, so no image files are needed.
// ---------------------------------------------------------------------------
// Shared by input handling and drawing so a card always renders where it can be clicked.
const int HAND_CARD_WIDTH = 110;
const int HAND_CARD_HEIGHT = 150;
const int HAND_CARD_GAP = 10;
const int HAND_BASE_Y = 500;
const int HAND_SELECT_LIFT = 20;

const Color UI_BG = {18, 16, 24, 255};
const Color UI_BG_ALT = {23, 19, 31, 255};
const Color UI_PANEL = {33, 25, 48, 245};
const Color UI_PANEL_DARK = {24, 18, 35, 245};
const Color UI_BUTTON = {62, 48, 88, 255};  // lighter than the panels for readability
const Color UI_ACCENT = {132, 92, 196, 255};
const Color UI_BORDER = {205, 200, 215, 255};
const Color UI_TEXT = {243, 238, 228, 255};
const Color UI_MUTED = {154, 148, 170, 255};
const Color CARD_FACE = {238, 230, 211, 255};
const Color CARD_INK = {26, 24, 30, 255};
const Color SUIT_RED = {190, 62, 72, 255};
const Color HP_BACK = {54, 20, 28, 255};
const Color HP_FILL = {186, 50, 62, 255};
const Color UI_PINK = {214, 150, 200, 255};

// Card sprite sheet: 4 rows (suit) x 13 columns (rank), each cell 48x64 px.
// Loaded in main() after the window exists, unloaded before the window closes.
Texture2D cardSheet;

// Subtle dark checkerboard floor used behind every screen.
void drawRetroBackground(){
    DrawRectangle(0, 0, DESIGN_WIDTH, DESIGN_HEIGHT, UI_BG);

    const int tile = 40;
    for(int y = 0; y < DESIGN_HEIGHT; y += tile){
        for(int x = 0; x < DESIGN_WIDTH; x += tile){
            if(((x/tile) + (y/tile)) % 2 == 0)
                DrawRectangle(x, y, tile, tile, UI_BG_ALT);
        }
    }
}

// Dark panel with a thin light border and small corner brackets.
void drawUIPanel(Rectangle r, Color fill){
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 2, UI_BORDER);

    const int len = 16;
    int x = (int)r.x;
    int y = (int)r.y;
    int right = (int)(r.x + r.width);
    int bottom = (int)(r.y + r.height);

    DrawLine(x, y, x + len, y, UI_ACCENT);
    DrawLine(x, y, x, y + len, UI_ACCENT);
    DrawLine(right - len, y, right, y, UI_ACCENT);
    DrawLine(right, y, right, y + len, UI_ACCENT);
    DrawLine(x, bottom, x + len, bottom, UI_ACCENT);
    DrawLine(x, bottom - len, x, bottom, UI_ACCENT);
    DrawLine(right - len, bottom, right, bottom, UI_ACCENT);
    DrawLine(right, bottom - len, right, bottom, UI_ACCENT);
}

// Health bar: dark red track, brighter red fill, thin outline.
void drawHealthBar(int x, int y, int width, int height, int current, int maxHealth){
    DrawRectangle(x, y, width, height, HP_BACK);

    if(maxHealth > 0 && current > 0){
        float ratio = (float)current / maxHealth;
        if(ratio > 1.0f) ratio = 1.0f;
        DrawRectangle(x, y, (int)(width * ratio), height, HP_FILL);
    }

    DrawRectangleLines(x, y, width, height, UI_BORDER);
}

// Text helper: positions a label by its centre instead of its left edge.
void drawCenteredText(const char* text, int centerX, int y, int fontSize, Color color){
    DrawText(text, centerX - MeasureText(text, fontSize)/2, y, fontSize, color);
}

// Reusable button look. The rectangle itself is unchanged, so clicks still work.
void drawUIButton(Rectangle r, const char* label, Color accent, int fontSize){
    bool hovering = CheckCollisionPointRec(getUIMousePosition(), r);
    DrawRectangleRec(r, hovering ? Fade(accent, 0.85f) : UI_BUTTON);
    DrawRectangleLinesEx(r, 2, hovering ? UI_TEXT : accent);
    drawCenteredText(label, (int)(r.x + r.width/2),
                     (int)(r.y + (r.height - fontSize)/2 - 2), fontSize, UI_TEXT);
}

// Small pixel-style suit symbol made from circles and triangles.
void drawSuitSymbol(int cx, int cy, int size, Suit suit, Color color){
    switch(suit){
        case HEARTS:
            DrawCircle(cx - size/4, cy - size/6, size/4, color);
            DrawCircle(cx + size/4, cy - size/6, size/4, color);
            DrawTriangle({(float)(cx - size/2), (float)(cy - size/8)},
                         {(float)(cx + size/2), (float)(cy - size/8)},
                         {(float)cx, (float)(cy + size/2)}, color);
            break;
        case DIAMONDS:
            DrawTriangle({(float)cx, (float)(cy - size/2)},
                         {(float)(cx - size/3), (float)cy},
                         {(float)cx, (float)(cy + size/2)}, color);
            DrawTriangle({(float)cx, (float)(cy - size/2)},
                         {(float)(cx + size/3), (float)cy},
                         {(float)cx, (float)(cy + size/2)}, color);
            break;
        case SPADES:
            DrawTriangle({(float)cx, (float)(cy - size/2)},
                         {(float)(cx - size/2), (float)cy},
                         {(float)(cx + size/2), (float)cy}, color);
            DrawCircle(cx - size/4, cy + size/6, size/4, color);
            DrawCircle(cx + size/4, cy + size/6, size/4, color);
            DrawRectangle(cx - size/8, cy + size/4, size/4, size/4, color);
            break;
        case CLUBS:
            DrawCircle(cx, cy - size/4, size/4, color);
            DrawCircle(cx - size/4, cy + size/8, size/4, color);
            DrawCircle(cx + size/4, cy + size/8, size/4, color);
            DrawRectangle(cx - size/8, cy + size/4, size/4, size/4, color);
            break;
        default: break;
    }
}

// Draws one card from the sprite sheet. Sheet layout:
// row = suit - 1 (hearts, diamonds, spades, clubs); column = A,2..10,J,Q,K.
void drawCardFace(int x, int y, int width, int height, Card c, bool selected){
    Rectangle r = {(float)x, (float)y, (float)width, (float)height};

    if(cardSheet.id != 0){
        int row = (int)c.suit - 1;
        int col = (c.rank == 14) ? 0 : c.rank - 1;
        if(row < 0) row = 0;
        if(row > 3) row = 3;
        if(col < 0) col = 0;
        if(col > 12) col = 12;

        Rectangle source = {(float)(col * 48), (float)(row * 64), 48, 64};
        Rectangle dest = {(float)x, (float)y, (float)width, (float)height};
        DrawTexturePro(cardSheet, source, dest, {0, 0}, 0.0f, WHITE);
    }
    else{
        // Fallback used if the sprite sheet could not be loaded.
        DrawRectangleRec(r, CARD_FACE);
        Color suitColor = (c.suit == HEARTS || c.suit == DIAMONDS) ? SUIT_RED : CARD_INK;
        string rank = getRankName(c.rank);
        DrawText(rank.c_str(), x + 12, y + 10, 22, suitColor);
        drawSuitSymbol(x + width/2, y + height/2, 34, c.suit, suitColor);
    }

    if(selected) DrawRectangleRec(r, Fade(UI_ACCENT, 0.18f));
    DrawRectangleLinesEx(r, selected ? 3 : 2, selected ? UI_ACCENT : CARD_INK);
}

// Card positions are calculated once and used by both drawing and mouse input.
int getHandStartX(int cardCount){
    int totalWidth = cardCount * HAND_CARD_WIDTH + (cardCount - 1) * HAND_CARD_GAP;
    return (DESIGN_WIDTH - totalWidth)/2;
}

Rectangle getHandCardRect(Hand &h, int index){
    int y = HAND_BASE_Y - (h.isSelected(index) ? HAND_SELECT_LIFT : 0);
    return {(float)(getHandStartX(h.getCount()) + index * (HAND_CARD_WIDTH + HAND_CARD_GAP)),
            (float)y, (float)HAND_CARD_WIDTH, (float)HAND_CARD_HEIGHT};
}

void drawHandPreview(Hand &hand){
    Card selectedCards[5];
    int selectedCount = hand.getSelectedCards(selectedCards);

    if(selectedCount == 0){
        drawCenteredText("SELECT CARDS TO PLAY", 640, 215, 26, UI_MUTED);
        return;
    }

    int cardWidth = 75;
    int cardHeight = 100;
    int cardGap = 10;
    int totalWidth = selectedCount * cardWidth + (selectedCount - 1) * cardGap;
    int startX = (DESIGN_WIDTH - totalWidth) / 2;
    int startY = 182;

    for(int i=0; i<selectedCount; i++){
        drawCardFace(startX + i * (cardWidth + cardGap), startY,
                     cardWidth, cardHeight, selectedCards[i], false);
    }

    HandResult preview = evaluateHand(selectedCards, selectedCount);
    int dmg = calcDamage(selectedCards, selectedCount, preview);
    drawCenteredText(getHandTypeName(preview.pType).c_str(), 640, 300, 26, UI_ACCENT);
    drawCenteredText(("MULTIPLIER x" + to_string(preview.mult)).c_str(), 640, 335, 20, UI_PINK);
    drawCenteredText(("POTENTIAL DAMAGE " + to_string(dmg)).c_str(), 640, 363, 22, SUIT_RED);
}

void generateCombinations(Hand &hand, Card currCards[], int currIndices[], int currCount, int start, BestMove &best){
    if(currCount > 0){  //evaluate the current combination
        HandResult result = evaluateHand(currCards, currCount);
        int damage = calcDamage(currCards, currCount, result);

        //check if the damage just calculated is stronger than the strongest hand found so far
        if(damage > best.damage){
            best.damage = damage;
            best.count = currCount;
            best.mult = result.mult;
            best.type = result.pType;

            //save the indices of the of the cards that produced this damage
            for(int i=0; i<currCount; i++) best.indices[i] = currIndices[i];
        }
    }

    if(currCount == 5) return;  //stop if cards selected = 5
    for(int i=start; i<hand.getCount(); i++){
        currCards[currCount] = hand.getCard(i);
        currIndices[currCount] = i;

        generateCombinations(hand, currCards, currIndices, currCount+1, i+1, best);
    }
}

void Combatant::enemySmartPlay(){
    Card currCards[5];
    int currIndices[5];
    BestMove best;

    generateCombinations(hand, currCards, currIndices, 0, 0, best);  //find the best combination
    for(int i=best.count-1; i>=0; i--){
        int index = best.indices[i];
        playedCards[playedCount++] = hand.removeCard(index);
    }
}

void drawPlayerHand(Hand &h){
    if(h.getCount() == 0) return;

    for(int i=0; i<h.getCount(); i++){
        Rectangle cardRect = getHandCardRect(h, i);
        drawCardFace((int)cardRect.x, (int)cardRect.y,
                     HAND_CARD_WIDTH, HAND_CARD_HEIGHT,
                     h.getCard(i), h.isSelected(i));
    }
}

//drawing functions
void drawPlayButton(Rectangle playButton){
    drawUIButton(playButton, "PLAY", UI_ACCENT, 25);
}

void drawSortButtons(Rectangle rankButton, Rectangle suitButton){
    drawUIButton(rankButton, "SORT RANK", UI_ACCENT, 17);
    drawUIButton(suitButton, "SORT SUIT", UI_ACCENT, 17);
}

void drawPlayedCard(Combatant &ct, int startY){
    int cardWidth = 90;
    int cardHeight = 120;
    int cardGap = 15;
    int count = ct.getPlayedCount();

    if(count == 0) return;

    int totalWidth = count * cardWidth + (count-1) * cardGap;
    int startX = (DESIGN_WIDTH - totalWidth)/2;

    for(int i=0; i<count; i++){
        drawCardFace(startX + i * (cardWidth + cardGap), startY,
                     cardWidth, cardHeight, ct.getPlayedCard(i), false);
    }
}

void drawConfirmButton(Rectangle confirmButton){
    drawUIButton(confirmButton, "CONFIRM", UI_ACCENT, 22);
}

void drawDiscardButton(Rectangle discardButton){
    drawUIButton(discardButton, "DISCARD", UI_ACCENT, 22);
}

// Small labelled badge with a suit icon, used for active status effects.
int getBadgeWidth(const char* label){
    return 30 + MeasureText(label, 12);
}

void drawStatusBadge(int x, int y, Suit suit, const char* label, Color color){
    int w = getBadgeWidth(label);
    DrawRectangle(x, y, w, 20, UI_PANEL_DARK);
    DrawRectangleLines(x, y, w, 20, color);
    drawSuitSymbol(x + 10, y + 10, 9, suit, color);
    DrawText(label, x + 18, y + 4, 12, UI_TEXT);
}

// UI-only memory of HP changes, so a LIFESTEAL badge can flash after healing.
struct HPChangeWatch{
    int lastHP;
    double flashUntil;
    HPChangeWatch(): lastHP(-1), flashUntil(0){}
};

HPChangeWatch statusWatches[2];

// Called when a new run starts so old HP values cannot trigger a false badge.
void resetStatusWatches(){
    statusWatches[0] = HPChangeWatch();
    statusWatches[1] = HPChangeWatch();
}

void drawStatusBadges(Combatant &c, int x, int y){
    int slot = (c.getType() == PLAYER) ? 0 : 1;
    HPChangeWatch &watch = statusWatches[slot];

    if(watch.lastHP < 0) watch.lastHP = c.getHealth();
    if(c.getHealth() > watch.lastHP) watch.flashUntil = GetTime() + 1.5;
    watch.lastHP = c.getHealth();

    int bx = x;

    if(GetTime() < watch.flashUntil){
        drawStatusBadge(bx, y, HEARTS, "LIFESTEAL", SUIT_RED);
        bx += getBadgeWidth("LIFESTEAL") + 6;
    }
    if(c.getBleedMeter() > 0){
        string label = "BLEED " + to_string(c.getBleedMeter()) + "/" + to_string(c.getBleedResist());
        drawStatusBadge(bx, y, DIAMONDS, label.c_str(), SUIT_RED);
        bx += getBadgeWidth(label.c_str()) + 6;
    }
    if(c.getBurnMeter() > 0){
        string label = "BURN " + to_string(c.getBurnMeter()) + "/" + to_string(c.getBurnResist());
        drawStatusBadge(bx, y, SPADES, label.c_str(), UI_TEXT);
        bx += getBadgeWidth(label.c_str()) + 6;
    }
    if(c.getShockMeter() > 0){
        string label = "SHOCK " + to_string(c.getShockMeter()) + "/" + to_string(c.getShockResist());
        drawStatusBadge(bx, y, CLUBS, label.c_str(), UI_ACCENT);
        bx += getBadgeWidth(label.c_str()) + 6;
    }
    if(c.getStunTurns() > 0){
        drawStatusBadge(bx, y, CLUBS, "STUNNED", UI_PINK);
    }
}

void drawEnemyPanel(Combatant &enemy){
    drawUIPanel({60, 24, 1160, 96}, UI_PANEL);
    DrawText("ENEMY", 84, 38, 16, UI_MUTED);

    string hp = to_string(enemy.getHealth()) + " / " + to_string(enemy.getMaxHealth()) + " HP";
    DrawText(hp.c_str(), 1196 - MeasureText(hp.c_str(), 20), 36, 20, UI_TEXT);

    drawStatusBadges(enemy, 84, 58);
    drawHealthBar(84, 84, 1112, 18, enemy.getHealth(), enemy.getMaxHealth());
}

void drawPlayerInfoPanel(Combatant &player){
    drawUIPanel({60, 656, 1160, 56}, UI_PANEL);
    DrawText("PLAYER", 80, 661, 14, UI_MUTED);
    drawStatusBadges(player, 145, 659);

    string hp = to_string(player.getHealth()) + " / " + to_string(player.getMaxHealth()) + " HP";
    DrawText(hp.c_str(), 80, 681, 18, UI_TEXT);
    drawHealthBar(300, 685, 560, 16, player.getHealth(), player.getMaxHealth());

    string coins = "COINS: " + to_string(player.getCoins());
    DrawText(coins.c_str(), 890, 681, 16, UI_ACCENT);
}

// Displays the hand name / multiplier / damage of the cards currently on the table.
// It only reads the played cards; it never changes gameplay state.
void drawAttackInfo(Combatant &ct){
    Card played[5];
    int count = ct.getPlayedCount();
    for(int i=0; i<count; i++) played[i] = ct.getPlayedCard(i);
    if(count == 0) return;

    HandResult shownResult = evaluateHand(played, count);
    int shownDamage = calcDamage(played, count, shownResult);

    drawCenteredText(getHandTypeName(shownResult.pType).c_str(), 640, 318, 24, UI_ACCENT);
    drawCenteredText(("MULTIPLIER x" + to_string(shownResult.mult)).c_str(), 640, 350, 20, UI_PINK);
    drawCenteredText(("DAMAGE " + to_string(shownDamage)).c_str(), 640, 378, 22, SUIT_RED);
}

void drawBattleScreen(Combatant &player, Combatant &enemy, BattleState battleState,
                      Rectangle playButton, Rectangle rankButton,
                      Rectangle suitButton, Rectangle discardButton){
    drawRetroBackground();
    drawEnemyPanel(enemy);
    drawUIPanel({60, 140, 1160, 270}, UI_PANEL_DARK);

    if(battleState == PLAYER_TURN){
        drawHandPreview(player.getHand());
        drawSortButtons(rankButton, suitButton);
        drawDiscardButton(discardButton);
        drawPlayButton(playButton);
    }
    else if(battleState == PLAYER_SHOW){
        drawCenteredText("PLAYER PLAYED", 640, 152, 24, UI_ACCENT);
        drawPlayedCard(player, 190);
        drawAttackInfo(player);
    }
    else if(battleState == ENEMY_SHOW){
        drawCenteredText("ENEMY PLAYED", 640, 152, 24, SUIT_RED);
        drawPlayedCard(enemy, 190);
        drawAttackInfo(enemy);
    }
    else if(battleState == PLAYER_LOST){
        DrawRectangle(0, 0, DESIGN_WIDTH, DESIGN_HEIGHT, Fade(BLACK, 0.7f));
        drawCenteredText("DEFEAT!", 640, 280, 60, SUIT_RED);
        drawCenteredText("YOU HAVE BEEN DEFEATED", 640, 360, 25, UI_TEXT);
    }

    drawPlayerHand(player.getHand());
    drawPlayerInfoPanel(player);
}

void Combatant::playSelected(){
    for(int i=hand.getCount()-1; i>=0; i--){
        if(hand.isSelected(i)){
            if(playedCount < 5){
                playedCards[playedCount++] = hand.removeCard(i);
            }
        }
    }
}

void startNextEncounter(Combatant &enemy, int encounter){
    if(encounter == 2) enemy = Combatant(ENEMY, 400, 20, 25, 25);
    else if(encounter == 3) enemy = Combatant(ENEMY, 500, 25, 30, 30);

    enemy.drawTillFull();
}

void drawMenuScreen(Rectangle startButton){
    drawRetroBackground();
    drawUIPanel({280, 170, 720, 420}, UI_PANEL_DARK);
    drawCenteredText("UNTITLED CARDLIKE", 640, 230, 56, UI_TEXT);
    DrawLine(400, 300, 880, 300, UI_ACCENT);
    drawUIButton(startButton, "START", UI_ACCENT, 24);
}

void drawUpgradeOption(Rectangle r, const char* name, const char* description, int level, Color accent){
    bool hover = CheckCollisionPointRec(getUIMousePosition(), r);
    drawUIPanel(r, hover ? Fade(UI_ACCENT, 0.25f) : UI_PANEL);

    DrawText(name, (int)r.x + 18, (int)r.y + 10, 20, accent);
    string lvl = "LVL " + to_string(level);
    DrawText(lvl.c_str(), (int)(r.x + r.width - 18 - MeasureText(lvl.c_str(), 16)),
             (int)r.y + 12, 16, UI_TEXT);
    DrawText(description, (int)r.x + 18, (int)r.y + 40, 14, UI_MUTED);
    DrawText("COST 5", (int)(r.x + r.width - 18 - MeasureText("COST 5", 14)),
             (int)r.y + 41, 14, UI_ACCENT);
}

void drawShopScreen(Combatant &player, Rectangle heartsButton, Rectangle diamondsButton,
                    Rectangle spadesButton, Rectangle clubsButton, Rectangle continueButton){
    drawRetroBackground();
    drawUIPanel({120, 60, 1040, 600}, UI_PANEL_DARK);
    drawCenteredText("ENCOUNTER CLEARED", 640, 90, 40, UI_TEXT);

    string coins = "COINS: " + to_string(player.getCoins());
    drawCenteredText(coins.c_str(), 640, 145, 24, UI_ACCENT);
    drawCenteredText("SPEND COINS ON A PERMANENT SUIT UPGRADE", 640, 185, 16, UI_MUTED);

    drawUpgradeOption(heartsButton, "HEARTS - LIFESTEAL", "Heals on scoring hearts",
                      player.getHeartUpgrade(), SUIT_RED);
    drawUpgradeOption(diamondsButton, "DIAMONDS - BLEED", "Bleed on scoring diamonds",
                      player.getDiamondUpgrade(), SUIT_RED);
    drawUpgradeOption(spadesButton, "SPADES - BURN", "Burn on scoring spades",
                      player.getSpadeUpgrade(), UI_TEXT);
    drawUpgradeOption(clubsButton, "CLUBS - SHOCK", "Stun on scoring clubs",
                      player.getClubsUpgrade(), UI_ACCENT);
    drawUIButton(continueButton, "CONTINUE", UI_ACCENT, 22);
}

void drawEndScreen(bool won, Rectangle restartButton){
    drawRetroBackground();
    drawUIPanel({280, 230, 720, 260}, UI_PANEL_DARK);

    if(won){
        drawCenteredText("RUN COMPLETE", 640, 275, 44, UI_ACCENT);
        drawCenteredText("ALL 3 ENCOUNTERS DEFEATED", 640, 350, 22, UI_TEXT);
    }
    else{
        drawCenteredText("RUN OVER", 640, 275, 44, SUIT_RED);
        drawCenteredText("YOUR JOURNEY ENDS HERE", 640, 350, 22, UI_TEXT);
    }

    drawUIButton(restartButton, "RESTART", UI_ACCENT, 24);
}

// Side tab + slide-out panel listing all nine poker hands.
void drawHandGuide(bool open){
    if(open){
        drawUIPanel(HAND_GUIDE_PANEL, UI_PANEL_DARK);
        drawCenteredText("POKER HANDS", 1060, 84, 22, UI_ACCENT);

        const char* names[9] = {"HIGH CARD", "PAIR", "TWO PAIR", "THREE OF A KIND",
                                "STRAIGHT", "FLUSH", "FULL HOUSE", "FOUR OF A KIND",
                                "STRAIGHT FLUSH"};
        int mults[9] = {1, 2, 3, 4, 5, 5, 6, 8, 10};
        int counts[9] = {1, 2, 4, 3, 5, 5, 5, 4, 5};

        Card examples[9][5] = {
            {Card(14, SPADES)},
            {Card(7, HEARTS), Card(7, CLUBS)},
            {Card(9, HEARTS), Card(9, DIAMONDS), Card(3, CLUBS), Card(3, SPADES)},
            {Card(5, DIAMONDS), Card(5, CLUBS), Card(5, SPADES)},
            {Card(5, HEARTS), Card(6, DIAMONDS), Card(7, CLUBS), Card(8, SPADES), Card(9, HEARTS)},
            {Card(2, HEARTS), Card(6, HEARTS), Card(9, HEARTS), Card(11, HEARTS), Card(13, HEARTS)},
            {Card(8, HEARTS), Card(8, DIAMONDS), Card(8, CLUBS), Card(13, SPADES), Card(13, HEARTS)},
            {Card(4, HEARTS), Card(4, DIAMONDS), Card(4, CLUBS), Card(4, SPADES)},
            {Card(9, HEARTS), Card(10, HEARTS), Card(11, HEARTS), Card(12, HEARTS), Card(13, HEARTS)}
        };

        for(int h=0; h<9; h++){
            int y = 118 + h*57;
            DrawText(names[h], 866, y, 14, UI_TEXT);
            string mult = "x" + to_string(mults[h]);
            DrawText(mult.c_str(), 1240 - MeasureText(mult.c_str(), 14), y, 14, UI_PINK);

            for(int c=0; c<counts[h]; c++)
                drawCardFace(866 + c*30, y + 18, 26, 34, examples[h][c], false);
        }
    }

    // Draw the tab last so it stays visible on top of the open panel.
    drawUIPanel(GUIDE_TAB, open ? Fade(UI_ACCENT, 0.5f) : UI_PANEL_DARK);
    const string tabLetters = "HANDS";
    for(int i=0; i<5; i++)
        DrawText(string(1, tabLetters[i]).c_str(), GUIDE_TAB.x + 14, GUIDE_TAB.y + 24 + i*17,
                 14, UI_TEXT);
}

//MAIN FUNCTION
int main(){
    
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Untitled Cardlike");
    SetTargetFPS(60);
    srand(time(0)); //seeding the randomizer

    cardSheet = LoadTexture("assets/the52cards.png");
    if(cardSheet.id == 0) cout << "WARNING: could not load assets/the52cards.png" << endl;
    
    //hands and filling hands
    Combatant player(PLAYER, 300, 15, 20, 20);  //ct, health, bleed, burn, shock
    HandResult result;
    bool hasDiscardedThisTurn = false;

    Combatant enemy(ENEMY, 300, 15, 20, 20);

    GameState gameState = MAIN_MENU;
    int currentEncounter = 1;
    int encounterRewards[] = {5, 7, 10};

    //battle state
    BattleState battleState = PLAYER_TURN;
    double showCardStartTime = 0;
    const double CARD_SHOW_DUR = 2.5;

    player.drawTillFull();
    enemy.drawTillFull();    

    bool showHandGuide = false;  // side tab toggles the poker-hand reference panel

    while (!WindowShouldClose()){
        //buttons
        // Four equal buttons centred as a group: total width 780, from x=250 to x=1030.
        // PLAY and SORT SUIT swapped places; SORT RANK stays where it was.
        Rectangle rankButton = {250, 420, 180, 55};
        Rectangle playButton = {450, 420, 180, 55};
        Rectangle discardButton = {650, 420, 180, 55};
        Rectangle suitButton = {850, 420, 180, 55};
        Rectangle startButton = {550, 480, 180, 55};
        Rectangle continueButton = {550, 570, 180, 55};
        Rectangle restartButton = {530, 470, 220, 55};
        Rectangle heartsButton = {250, 350, 350, 70};
        Rectangle diamondsButton = {680, 350, 350, 70};
        Rectangle spadesButton = {250, 440, 350, 70};
        Rectangle clubsButton = {680, 440, 350, 70};

        Vector2 mousePos = getUIMousePosition();
        bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        // The side tab works in every game state. While the guide is open, other
        // clicks are consumed so they cannot play cards or buy upgrades underneath.
        if(clicked && CheckCollisionPointRec(mousePos, GUIDE_TAB)){
            showHandGuide = !showHandGuide;
        }
        else if(clicked && showHandGuide){
            // Guide open: ignore other clicks this frame.
        }
        // else-if matters: without it, the same START click is also processed as a
        // battle click on the first frame, which can select a card immediately.
        else if(clicked && gameState == MAIN_MENU){
            if(CheckCollisionPointRec(mousePos, startButton)){
                gameState = BATTLE;
                battleState = PLAYER_TURN;
            }
        }
        else if(clicked && gameState == BATTLE && battleState == PLAYER_TURN){
            if(CheckCollisionPointRec(mousePos, playButton)){
                if(player.getHand().getSelectedCount() > 0){
                    player.playSelected();
                    showCardStartTime = GetTime();
                    battleState = PLAYER_SHOW;
                    cout << "\nPLAYER PLAYED " << player.getPlayedCount() << " CARDS!" << endl;
                }
            }
            else if(CheckCollisionPointRec(mousePos, rankButton)) player.getHand().sortByRank();
            else if(CheckCollisionPointRec(mousePos, suitButton)) player.getHand().sortBySuit();
            else if(CheckCollisionPointRec(mousePos, discardButton)){
                if(!hasDiscardedThisTurn && player.getHand().getSelectedCount() > 0){
                    player.discardSelected();
                    hasDiscardedThisTurn = true;
                    cout << "CARDS DISCARDED!" << endl;
                }
                else if(hasDiscardedThisTurn){
                    cout << "CAN'T DISCARD AGAIN" << endl;
                }
            }
            else handlePlayerHandInput(player.getHand());
        }

        else if(clicked && gameState == SHOP){
            if(CheckCollisionPointRec(mousePos, heartsButton)){
                if(player.purchaseUpgrade(HEARTS)) cout << "HEARTS UPGRADED!" << endl;
                else cout << "NOT ENOUGH COINS!" << endl;
            }
            else if(CheckCollisionPointRec(mousePos, diamondsButton)){
                if(player.purchaseUpgrade(DIAMONDS)) cout << "DIAMONDS UPGRADED!" << endl;
                else cout << "NOT ENOUGH COINS!" << endl;
            }
            else if(CheckCollisionPointRec(mousePos, spadesButton)){
                if(player.purchaseUpgrade(SPADES)) cout << "SPADES UPGRADED!" << endl;
                else cout << "NOT ENOUGH COINS!" << endl;
            }
            else if(CheckCollisionPointRec(mousePos, clubsButton)){
                if(player.purchaseUpgrade(CLUBS)) cout << "CLUBS UPGRADED!" << endl;
                else cout << "NOT ENOUGH COINS!" << endl;
            }

            else if(CheckCollisionPointRec(mousePos, continueButton)){
               currentEncounter++;
               startNextEncounter(enemy, currentEncounter);
               battleState = PLAYER_TURN;
               gameState = BATTLE;
               cout << "\nSTARTING ENCOUNTER " << currentEncounter << "!" << endl;
               cout << "PLAYER COINS: " << player.getCoins() << endl;
               hasDiscardedThisTurn = false;
            }
        }
        else if(clicked && (gameState == RUN_WON || gameState == RUN_LOST) &&
                 CheckCollisionPointRec(mousePos, restartButton)){
            // Full reset: same values the combatants were created with at startup.
            player = Combatant(PLAYER, 300, 15, 20, 20);
            enemy = Combatant(ENEMY, 300, 15, 20, 20);
            player.drawTillFull();
            enemy.drawTillFull();
            currentEncounter = 1;
            gameState = BATTLE;
            battleState = PLAYER_TURN;
            hasDiscardedThisTurn = false;
            resetStatusWatches();
            cout << "\nNEW RUN STARTED!" << endl;
        }
        //PLAYER'S CARDS HAVE BEEN DISPLAYED FOR 3 SECONDS
        if(gameState == BATTLE && battleState == PLAYER_SHOW){
            if(GetTime() - showCardStartTime >= CARD_SHOW_DUR){
                cout << "\n--------PLAYER TURN--------\n" << endl;
                Card played[5];
                for(int i=0; i<player.getPlayedCount(); i++) played[i] = player.getPlayedCard(i);
                
                //EVALUATE HAND AND CALCULATE DAMAGE
                result = evaluateHand(played, player.getPlayedCount());
                int damage = calcDamage(played, player.getPlayedCount(), result);
                cout << getHandTypeName(result.pType) << " DETECTED!" << endl;
                cout << "DAMAGE DEALT: " << damage << endl;
                enemy.takeDamage(damage);
                cout << "ENEMY HP: " << enemy.getHealth() << "/" << enemy.getMaxHealth() << endl;

                //PLAYER SUIT EFFECTS
                calcHeartsHealing(played, player.getPlayedCount(), result, player);
                calcDiamondsBleed(played, player.getPlayedCount(), result, player, enemy);
                calcSpadeBurn(played, player.getPlayedCount(), result, player, enemy);
                calcClubsShock(played, player.getPlayedCount(), result, player, enemy);

                //CHECK IF ENEMY DIED
                if(enemy.getHealth() <= 0){
                    int reward = encounterRewards[currentEncounter-1];
                    player.addCoins(reward);
                    cout << "\nENCOUNTER CLEARED!" << endl;
                    cout << "COINS EARNED: " << reward << endl;
                    player.refreshPlayer();
                    if(currentEncounter == 3) gameState = RUN_WON;
                    else gameState = SHOP;
                    player.discardPlayed();
                    player.drawTillFull();
                }

                //ENEMY SURVIVED: PREPARE ITS TURN
                else{
                    player.discardPlayed();
                    if(enemy.skipTurn()){
                        cout << "\nENEMY IS STUNNED! IT CANNOT ATTACK!" << endl;
                        enemy.discardPlayed();
                        enemy.drawTillFull();
                        player.drawTillFull();
                        hasDiscardedThisTurn = false;
                        battleState = PLAYER_TURN;
                    }
                    else{
                        enemy.enemySmartPlay();
                        showCardStartTime = GetTime();
                        battleState = ENEMY_SHOW;
                        cout << "\nENEMY PLAYED " << enemy.getPlayedCount() << " CARDS!" << endl;
                    }
                }
            }
        }
        //ENEMY'S CARDS HAVE BEEN DISPLAYED FOR 3 SECONDS
        else if(gameState == BATTLE && battleState == ENEMY_SHOW){
            if(GetTime() - showCardStartTime >= CARD_SHOW_DUR){
                cout << "\n--------ENEMY TURN--------\n" << endl;
                Card enemyPlayed[5];
                for(int i=0; i<enemy.getPlayedCount(); i++) enemyPlayed[i] = enemy.getPlayedCard(i);
                
                HandResult enemyResult = evaluateHand(enemyPlayed, enemy.getPlayedCount());
                int enemyDmg = calcDamage(enemyPlayed, enemy.getPlayedCount(), enemyResult);
                cout << getHandTypeName(enemyResult.pType) << " DETECTED!" << endl;
                cout << "DAMAGE DEALT: " << enemyDmg << endl;
                player.takeDamage(enemyDmg);
                cout << "PLAYER HP: " << player.getHealth() << "/" << player.getMaxHealth() << endl;
                //ENEMY SUIT EFFECTS
                calcHeartsHealing(enemyPlayed, enemy.getPlayedCount(), enemyResult, enemy);
                calcDiamondsBleed(enemyPlayed, enemy.getPlayedCount(), enemyResult, enemy, player);
                calcSpadeBurn(enemyPlayed, enemy.getPlayedCount(), enemyResult, enemy, player);
                calcClubsShock(enemyPlayed, enemy.getPlayedCount(), enemyResult, enemy, player);

                if(player.getHealth() <= 0){
                    battleState = PLAYER_LOST;
                    gameState = RUN_LOST;
                }

                //CLEAN UP BOTH COMBATANTS' PLAYED CARDS
                enemy.discardPlayed();
                enemy.drawTillFull();
                player.drawTillFull();
                hasDiscardedThisTurn = false;

                //check if the player is stunned
                if(gameState == BATTLE){
                    if(player.skipTurn()){
                        cout << "\nPLAYER IS STUNNED! PLAYER'S TURN IS SKIPPED!" << endl;
                        cout << "ENEMY GETS AN EXTRA TURN!" << endl;

                        enemy.enemySmartPlay();
                        showCardStartTime = GetTime();
                        battleState = ENEMY_SHOW;
                        cout << "\nENEMY PLAYED " << enemy.getPlayedCount() << " CARDS!" << endl;
                    }
                    else battleState = PLAYER_TURN;
                }
            }
        }

        BeginDrawing();
        ClearBackground(UI_BG);

        // Everything is authored in 1280x720 design space and scaled to the window.
        rlPushMatrix();
        rlScalef(UI_SCALE_X, UI_SCALE_Y, 1.0f);

        switch(gameState){
            case MAIN_MENU:
                drawMenuScreen(startButton);
                break;
            case BATTLE:
                drawBattleScreen(player, enemy, battleState,
                                 playButton, rankButton, suitButton, discardButton);
                break;
            case SHOP:
                drawShopScreen(player, heartsButton, diamondsButton,
                               spadesButton, clubsButton, continueButton);
                break;
            case RUN_WON:
                drawEndScreen(true, restartButton);
                break;
            case RUN_LOST:
                drawEndScreen(false, restartButton);
                break;
        }

        drawHandGuide(showHandGuide);

        rlPopMatrix();
        EndDrawing();
    }
    UnloadTexture(cardSheet);
    CloseWindow();
    return 0;
}
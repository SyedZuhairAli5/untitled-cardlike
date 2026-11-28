#include "raylib.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
using namespace std;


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

void handlePlayerHandInput(Hand &h){
    const int CARD_WIDTH = 110;
    const int CARD_HEIGHT = 150;
    const int CARD_GAP = 10;
    if(h.getCount() == 0) return;

    int totalWidth = h.getCount() * CARD_WIDTH + (h.getCount() - 1) * CARD_GAP;
    int startX = (1280 - totalWidth)/2;
    int baseY = 520;

    Vector2 mousePos = GetMousePosition();

    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        for(int i=0; i<h.getCount(); i++){
            int x = startX + i * (CARD_WIDTH + CARD_GAP);
            int y = baseY;
            if(h.isSelected(i)) y-= 20;  //lift selected cards

            Rectangle cardRect = {(float)x, (float)y, (float)CARD_WIDTH, (float)CARD_HEIGHT};

            if(CheckCollisionPointRec(mousePos, cardRect)){  //check whether this card was clicked or not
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

void performEnemyTurn(Combatant &player, Combatant &enemy, BattleState &battleState){
    if(enemy.skipTurn()){  //check if stunned
        cout << "\nENEMY IS STUNNED! IT CANNOT ATTACK!" << endl;
        return;
    }

    cout << "\n--------ENEMY TURN--------\n" << endl;
    enemy.enemySmartPlay();
    Card enemyPlayed[5];

    for(int i=0; i<enemy.getPlayedCount(); i++) enemyPlayed[i] = enemy.getPlayedCard(i);

    HandResult enemyResult = evaluateHand(enemyPlayed, enemy.getPlayedCount());
    int enemyDmg = calcDamage(enemyPlayed, enemy.getPlayedCount(), enemyResult);
    cout << getHandTypeName(enemyResult.pType) << " DETECTED!" << endl;

    cout << "Scoring cards:\n";
    for(int i=0; i<enemy.getPlayedCount(); i++){
        if(enemyResult.scoringCard[i]) enemyPlayed[i].displayCard();
    }

    cout << "\nMultiplier: " << enemyResult.mult << endl;
    cout << "DAMAGE DEALT: " << enemyDmg << endl;
    player.takeDamage(enemyDmg);

    cout << "PLAYER HP: " << player.getHealth() << "/" << player.getMaxHealth() << endl << endl;

    //enemy suit effects
    calcHeartsHealing(enemyPlayed, enemy.getPlayedCount(), enemyResult, enemy);
    calcDiamondsBleed(enemyPlayed, enemy.getPlayedCount(), enemyResult, enemy, player);
    calcSpadeBurn(enemyPlayed, enemy.getPlayedCount(), enemyResult, enemy ,player);
    calcClubsShock(enemyPlayed, enemy.getPlayedCount(), enemyResult, enemy, player);

    if(player.getHealth() <= 0) battleState = PLAYER_LOST;

    enemy.discardPlayed();
    enemy.drawTillFull();
}

void drawHandPreview(Hand &hand){
    Card selectedCards[5];
    int selectedCount = hand.getSelectedCards(selectedCards);

    if(selectedCount == 0){
        DrawText("NO CARDS SELECTED", 490, 300, 22, WHITE);
        return;
    }

    int cardWidth = 75;
    int cardHeight = 100;
    int cardGap = 10;
    int totalWidth = selectedCount * cardWidth + (selectedCount - 1) * cardGap;
    int startX = (1280 - totalWidth) / 2;
    int startY = 100;

    for(int i=0; i<selectedCount; i++){
        int x = startX + i * (cardWidth + cardGap);
        int y = startY;

        Rectangle cardRect = {(float)x, (float)y, (float)cardWidth, (float)cardHeight};
        DrawRectangleRec(cardRect, WHITE);
        DrawRectangleLinesEx(cardRect, 2, BLACK);
        string rank = getRankName(selectedCards[i].rank);
        string suit = getSuit(selectedCards[i].suit);
        Color suitColor = (selectedCards[i].suit == HEARTS || selectedCards[i].suit == DIAMONDS) ? RED : BLACK;
        DrawText(rank.c_str(), x+8, y+8, 22, BLACK);
        DrawText(suit.c_str(), x+8, y+45, 14, suitColor);
    }

    HandResult preview = evaluateHand(selectedCards, selectedCount);
    int dmg = calcDamage(selectedCards, selectedCount, preview);
    string handName = getHandTypeName(preview.pType);
    DrawText(handName.c_str(), 500, 225, 28, YELLOW);
    string multiplier = "MULTIPLIER: x" + to_string(preview.mult);
    DrawText(multiplier.c_str(), 500, 265, 22, WHITE);
    string damageText = "POTENTIAL DAMAGE: " + to_string(dmg);
    DrawText(damageText.c_str(), 500, 300, 25, GREEN);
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
    const int CARD_WIDTH = 110;
    const int CARD_HEIGHT = 150;
    const int CARD_GAP = 10;
    if(h.getCount() == 0) return;

    int totalWidth = h.getCount() * CARD_WIDTH + (h.getCount() - 1) * CARD_GAP;
    int startX = (1280 - totalWidth)/2;
    int baseY = 520;

    Vector2 mousePos = GetMousePosition();

    for(int i=0; i<h.getCount(); i++){  //display each card in hand
        int x = startX + i * (CARD_WIDTH + CARD_GAP);
        int y = baseY;

        if(h.isSelected(i)) y-= 20;  //lift selected cards

        Rectangle cardRect = {(float)x, (float)y, (float)CARD_WIDTH, (float)CARD_HEIGHT};
   
        if(h.isSelected(i)) DrawRectangleRec(cardRect, SKYBLUE);
        else DrawRectangleRec(cardRect, WHITE);
        DrawRectangleLinesEx(cardRect, 2, BLACK);  //outline

        Card c = h.getCard(i);
        string rank = getRankName(c.rank);
        string suit = getSuit(c.suit);

        Color suitColor = (c.suit == HEARTS || c.suit == DIAMONDS)? RED:BLACK;

        DrawText(rank.c_str(), x+10, y+10, 25, BLACK);
        DrawText(suit.c_str(), x+10, y+55, 18, suitColor);
    }
}

//drawing functions
void drawPlayButton(Rectangle playButton){
    Vector2 mousePos = GetMousePosition();
    bool hovering = CheckCollisionPointRec(mousePos, playButton);

    Color buttonColour = hovering? DARKBLUE: BLUE;
    DrawRectangleRec(playButton, buttonColour);
    DrawRectangleLinesEx(playButton, 2, BLACK);
    DrawText("PLAY", playButton.x + 62, playButton.y + 15, 25, WHITE);
}

void drawSortButtons(Rectangle rankButton, Rectangle suitButton){
    DrawRectangleRec(rankButton, DARKBLUE);
    DrawRectangleLinesEx(rankButton, 2, BLACK);
    DrawText("SORT RANK", rankButton.x + 25, rankButton.y + 17, 20, WHITE);

    DrawRectangleRec(suitButton, DARKBLUE);
    DrawRectangleLinesEx(suitButton, 2, BLACK);
    DrawText("SORT SUIT", suitButton.x + 30, suitButton.y + 17, 20, WHITE);

}

void drawPlayedCard(Combatant &ct, int startY){
    int cardWidth = 90;
    int cardHeight = 120;
    int cardGap = 15;
    int count = ct.getPlayedCount();

    if(count == 0) return;

    int totalWidth = count * cardWidth + (count-1) * cardGap;
    int startX = (1280-totalWidth)/2;

    for(int i=0; i<count; i++){
        int x = startX + i* (cardWidth+cardGap);
        int y = startY;
        Rectangle cardRect = {(float)x, (float)y, (float)cardWidth, (float)cardHeight};

        DrawRectangleRec(cardRect, WHITE);
        DrawRectangleLinesEx(cardRect, 2, BLACK);

        Card c = ct.getPlayedCard(i);
        string rank = getRankName(c.rank);
        string suit = getSuit(c.suit);
        Color suitColor = (c.suit == HEARTS || c.suit == DIAMONDS)? RED:BLACK;
        DrawText(rank.c_str(), x+10, y+10, 25, BLACK);
        DrawText(suit.c_str(), x+10, y+55, 16, suitColor);
    }
}

void drawConfirmButton(Rectangle confirmButton){
    Vector2 mousePos = GetMousePosition();
    bool hovering = CheckCollisionPointRec(mousePos, confirmButton);
    Color buttonColour = hovering? DARKBLUE: BLUE;
    DrawRectangleRec(confirmButton, buttonColour);
    DrawRectangleLinesEx(confirmButton, 2, BLACK);
    DrawText("CONFIRM", confirmButton.x+35, confirmButton.y+15, 25, WHITE);
}

void drawDiscardButton(Rectangle discardButton){
    Vector2 mousePos = GetMousePosition();
    bool hovering = CheckCollisionPointRec(mousePos, discardButton);
    Color buttonColour = hovering? DARKBLUE: BLUE;
    DrawRectangleRec(discardButton, buttonColour);
    DrawRectangleLinesEx(discardButton, 2, BLACK);
    DrawText("DISCARD", discardButton.x + 35, discardButton.y + 15, 25, WHITE);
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

//MAIN FUNCTION
int main(){
    
    InitWindow(1280, 720, "Untitled Cardlike");
    SetTargetFPS(60);
    srand(time(0)); //seeding the randomizer
    
    //hands and filling hands
    Combatant player(PLAYER, 300, 15, 20, 20);  //ct, health, bleed, burn, shock
    HandResult result;
    bool hasDiscardedThisTurn = false;

    Combatant enemy(ENEMY, 300, 15, 20, 20);

    GameState gameState = BATTLE;
    int currentEncounter = 1;
    int encounterRewards[] = {5, 7, 10};

    //battle state
    BattleState battleState = PLAYER_TURN;
    double showCardStartTime = 0;
    const double CARD_SHOW_DUR = 1.5;

    player.drawTillFull();
    enemy.drawTillFull();    

    while (!WindowShouldClose()){
        //buttons
        Rectangle playButton = {560, 420, 180, 55};
        Rectangle rankButton = {140, 420, 180, 55};
        Rectangle suitButton = {770, 420, 180, 55};
        Rectangle startButton = {550, 480, 180, 55};
        Rectangle continueButton = {550, 570, 180, 55};
        Rectangle heartsButton = {250, 350, 350, 70};
        Rectangle diamondsButton = {680, 350, 350, 70};
        Rectangle spadesButton = {250, 440, 350, 70};
        Rectangle clubsButton = {680, 440, 350, 70};
        Rectangle discardButton = {350, 420, 180, 55};
        Rectangle confirmButton = {550, 420, 180, 55};

        Vector2 mousePos = GetMousePosition();  

        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && gameState == MAIN_MENU){
            if(CheckCollisionPointRec(mousePos, startButton)){
                gameState = BATTLE;
                battleState = PLAYER_TURN;
            }
        }

        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && gameState == BATTLE && battleState == PLAYER_TURN){
            if(CheckCollisionPointRec(mousePos, playButton)){
                if(player.skipTurn()){
                    cout << "\nPLAYER IS STUNNED! YOU CAN'T PLAY THIS ROUND!" << endl;
                    hasDiscardedThisTurn = false;
                    if(battleState == PLAYER_LOST) gameState = RUN_LOST;
                }
                else if(player.getHand().getSelectedCount() > 0){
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

        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && gameState == SHOP){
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

                if(gameState == BATTLE) battleState = PLAYER_TURN;
            }
        }

        BeginDrawing();
        ClearBackground(DARKGREEN);

        switch(gameState){
            case MAIN_MENU:{
                DrawText("UNTITLED CARDLIKE", 420, 220, 45, GOLD);
                DrawRectangleRec(startButton, RED);
                DrawRectangleLinesEx(startButton, 2, BLACK);
                DrawText("PLAY", 575, 495, 22, WHITE);
                break;
            }
            case BATTLE:{
                if(gameState == BATTLE){
                    if(battleState == PLAYER_TURN){
                        drawHandPreview(player.getHand());
                        drawSortButtons(rankButton, suitButton);
                        drawDiscardButton(discardButton);
                        drawPlayButton(playButton);
                        drawPlayerHand(player.getHand());
                    }
                    else if(battleState == PLAYER_SHOW){
                        DrawText("PLAYER PLAYED", 535, 120, 30, GOLD);
                        drawPlayedCard(player, 180);
                        drawPlayerHand(player.getHand());
                    }
                    else if(battleState == ENEMY_SHOW){
                        DrawText("ENEMY PLAYED", 535, 120, 30, RED);
                        drawPlayedCard(enemy, 180);
                        drawPlayerHand(player.getHand());
                    }
                    else if(battleState == PLAYER_LOST){
                        DrawRectangle(0, 0, 1280, 720, Fade(BLACK, 0.7f));
                        DrawText("DEFEAT!", 510, 280, 60, RED);
                        DrawText("YOU HAVE BEEN DEFEATED", 405, 360, 25, WHITE);
                    }
                }
                break;
            }
            case SHOP:{
                DrawText("ENCOUNTER CLEARED!", 420, 100, 45, GOLD);
                string coinsText = "TOTAL COINS: " + to_string(player.getCoins());
                DrawText(coinsText.c_str(), 520, 180, 25, WHITE);

                //hearts
                DrawRectangleRec(heartsButton, MAROON);
                DrawRectangleLinesEx(heartsButton, 2, WHITE);
                DrawText("HEARTS - LIFESTEAL", 280, 365, 20, WHITE);
                DrawText(("LEVEL: " + to_string(player.getHeartUpgrade())).c_str(), 280, 390, 16, WHITE);
                //diamonds
                DrawRectangleRec(diamondsButton, GOLD);
                DrawRectangleLinesEx(diamondsButton, 2, WHITE);
                DrawText("DIAMONDS - BLEED", 710, 365, 20, BLACK);
                DrawText(("LEVEL: " + to_string(player.getDiamondUpgrade())).c_str(), 710, 390, 16, BLACK);
                //spades
                DrawRectangleRec(spadesButton, DARKBLUE);
                DrawRectangleLinesEx(spadesButton, 2, WHITE);
                DrawText("SPADES - BURN", 280, 455, 20, WHITE);
                DrawText(("LEVEL: " + to_string(player.getSpadeUpgrade())).c_str(), 280, 480, 16, WHITE);
                //clubs
                DrawRectangleRec(clubsButton, BLACK);
                DrawRectangleLinesEx(clubsButton, 2, WHITE);
                DrawText("CLUBS - SHOCK", 710, 455, 20, WHITE);
                DrawText(("LEVEL: " + to_string(player.getClubsUpgrade())).c_str(), 710, 480, 16, WHITE);
                //continue
                DrawRectangleRec(continueButton, BLUE);
                DrawRectangleLinesEx(continueButton, 2, BLACK);
                DrawText("CONTINUE", 575, 585, 22, WHITE);
                break;
            }
            case RUN_WON:
                DrawText("YOU BEAT ALL 3 ENCOUNTERS!", 290, 300, 40, GOLD); break;
            case RUN_LOST:
                 DrawText("YOUR RUN IS OVER!", 420, 300, 45, RED); break;
        }
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
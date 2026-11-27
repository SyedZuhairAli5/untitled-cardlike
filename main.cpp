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
    PLAYER_WON,
    PLAYER_LOST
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
    int bleedResist, bleedMeter;
    int burnResist, burnMeter;
    int shockResist, shockMeter, stunTurns;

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
Combatant::Combatant(CombatantType c, int h, int bR, int bnR, int sR): hand(c == PLAYER?"PLAYER":"ENEMY"), ct(c), health(h), maxHealth(h), playedCount(0), bleedResist(bR),bleedMeter(0), burnResist(bnR), burnMeter(0), shockResist(sR), shockMeter(0), stunTurns(0){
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
    attacker.heal(healing);
    cout << "HEARTS LIFESTEAL ACTIVATED!" << endl;
    cout << attacker.getCombatantName() << " HEALED: " << healing << " HP" << endl;
    cout << attacker.getCombatantName() << " HP: " << attacker.getHealth() << "/" << attacker.getMaxHealth() << endl;
}

void calcDiamondsBleed(Card cards[], int count, HandResult result, Combatant &target){
    for(int i=0; i<count; i++){
        if(result.scoringCard[i] && cards[i].suit == DIAMONDS) target.addBleed(cards[i].rank);
    }

    if(target.getBleedMeter() < target.getBleedResist()) return;
    target.applyBleed();
    cout << "DIAMONDS BLEED ACTIVATED!" << endl;
    cout << target.getCombatantName() << " HP: " << target.getHealth() << "/" << target.getMaxHealth() << endl;
}

void calcSpadeBurn(Card cards[], int count, HandResult result, Combatant &target){  //basically a stronger version of bleed but harder to proc
    for(int i=0; i<count; i++){
        if(result.scoringCard[i] && cards[i].suit == SPADES) target.addBurn(cards[i].rank);
    }

    if(target.getBurnMeter() < target.getBurnResist()) return;
    target.applyBurn();
    cout << "SPADES BURN ACTIVATED!" << endl;
    cout << target.getCombatantName() << " HP: " << target.getHealth() << "/" << target.getMaxHealth() << endl;
}

void calcClubsShock(Card cards[], int count, HandResult result, Combatant &target){
    for(int i=0; i<count; i++){
        if(result.scoringCard[i] && cards[i].suit == CLUBS) target.addShock(cards[i].rank);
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
    calcDiamondsBleed(enemyPlayed, enemy.getPlayedCount(), enemyResult, player);
    calcSpadeBurn(enemyPlayed, enemy.getPlayedCount(), enemyResult, player);
    calcClubsShock(enemyPlayed, enemy.getPlayedCount(), enemyResult, player);

    if(player.getHealth() <= 0) battleState = PLAYER_LOST;

    enemy.discardPlayed();
    enemy.drawTillFull();
}

void drawHandPreview(Hand &hand){
    Card selectedCards[5];
    int selectedCount = hand.getSelectedCards(selectedCards);

    if(selectedCount == 0){
        DrawText("NO CARDS SELECTED", 390, 310, 22, WHITE);
        return;
    }

    HandResult preview = evaluateHand(selectedCards, selectedCount);
    int dmg = calcDamage(selectedCards, selectedCount, preview);
    string handName = getHandTypeName(preview.pType);

    DrawText(handName.c_str(), 500, 285, 30, YELLOW);
    string multiplier = "MULTIPLIER: x" + to_string(preview.mult);
    DrawText(multiplier.c_str(), 500, 325, 22, WHITE);
    string damageText = "POTENTIAL DAMAGE: " + to_string(dmg);
    DrawText(damageText.c_str(), 500, 360, 25, GREEN);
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

void Combatant::playSelected(){
    for(int i=hand.getCount()-1; i>=0; i--){
        if(hand.isSelected(i)){
            if(playedCount < 5){
                playedCards[playedCount++] = hand.removeCard(i);
            }
        }
    }
}

//MAIN FUNCTION
int main(){
    HandResult result;

    InitWindow(1280, 720, "Untitled Cardlike");
    SetTargetFPS(60);
    srand(time(0)); //seeding the randomizer

    //hands and filling hands
    Combatant player(PLAYER, 300, 15, 20, 20);  //ct, bleed, burn, shock
    Combatant enemy(ENEMY, 300, 15, 20, 20);

    //battle state
    BattleState battleState = PLAYER_TURN;

    player.drawTillFull();
    enemy.drawTillFull();    


    while (!WindowShouldClose()){
        Rectangle playButton = {550, 420, 180, 55};
        Rectangle rankButton = {330, 420, 180, 55};
        Rectangle suitButton = {770, 420, 180, 55};

        Vector2 mousePos = GetMousePosition();  

        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && battleState == PLAYER_TURN){
            
            if(CheckCollisionPointRec(mousePos, playButton)){
                if(player.skipTurn()){
                    cout << "\nPLAYER IS STUNNED! YOU CAN'T PLAY THIS ROUND!" << endl;
                    performEnemyTurn(player, enemy, battleState);
                }

                else if(player.getHand().getSelectedCount() > 0){
                    player.playSelected();
                    
                    //evaluating the player's hand
                    cout << "\n--------PLAYER TURN--------\n" << endl;
                    Card played[5];
                    for(int i=0; i<player.getPlayedCount(); i++) played[i] = player.getPlayedCard(i);

                    result = evaluateHand(played, player.getPlayedCount());
                    int damage = calcDamage(played, player.getPlayedCount(), result);
                    
                    cout << getHandTypeName(result.pType) << " DETECTED!" << endl;
 
                    cout << "Scoring cards:\n";
                    for(int i=0; i<player.getPlayedCount(); i++){
                        if(result.scoringCard[i]){
                            played[i].displayCard();
                        }
                    }
                    cout << "\nMultiplier: " << result.mult << endl;
                    cout << "DAMAGE DEALT: " << damage << endl;

                    enemy.takeDamage(damage);
                    cout << "ENEMY HP: " << enemy.getHealth() << "/" << enemy.getMaxHealth() << endl << endl;

                    //checking suit effects
                    calcHeartsHealing(played, player.getPlayedCount(), result, player);
                    calcDiamondsBleed(played, player.getPlayedCount(), result, enemy);
                    calcSpadeBurn(played, player.getPlayedCount(), result, enemy);
                    calcClubsShock(played, player.getPlayedCount(), result, enemy);

                    //check if enemy is defeat
                    if(enemy.getHealth() <= 0) battleState = PLAYER_WON;

                    //ENEMY RETALIATION
                    if(battleState == PLAYER_TURN){
                        performEnemyTurn(player, enemy, battleState);
                    }

                    player.discardPlayed();
                    player.drawTillFull();

                    if(battleState == PLAYER_WON){
                        cout << "\nENEMY DEFEATED! YOU WIN!" << endl;
                    }
                    if(battleState == PLAYER_LOST){
                        cout << "\nYOU HAVE BEEN DEFEATED!" << endl;
                    }
                }
            }
            else if(CheckCollisionPointRec(mousePos, rankButton)) player.getHand().sortByRank();
            else if(CheckCollisionPointRec(mousePos, suitButton)) player.getHand().sortBySuit();
            else handlePlayerHandInput(player.getHand());
        }

        BeginDrawing();

        ClearBackground(DARKGREEN);

        if(battleState == PLAYER_TURN){
            drawHandPreview(player.getHand());
            drawSortButtons({330, 420, 180, 55}, {770, 420, 180, 55});
            drawPlayButton({550, 420, 180, 55});
            drawPlayerHand(player.getHand());
        }

        else if(battleState == PLAYER_WON){
            DrawRectangle(0, 0, 1280, 720, Fade(BLACK, 0.7f));
            DrawText("VICTORY!", 490, 280, 60, GOLD);
            DrawText("THE ENEMY HAS BEEN DEFEATED", 390, 360, 25, WHITE);
        }

        else if(battleState == PLAYER_LOST){
            DrawRectangle(0, 0, 1280, 720, Fade(BLACK, 0.7f));
            DrawText("DEFEAT!", 510, 280, 60, RED);
            DrawText("YOU HAVE BEEN DEFEATED", 405, 360, 25, WHITE);
        }
        
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
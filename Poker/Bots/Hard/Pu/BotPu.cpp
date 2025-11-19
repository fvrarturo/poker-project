#include "BotPu.hpp"

// Small value used for floating point comparison in random choice
const double eps = 0.001;

// Number of iterations for the learning loop in each round
const int iter_lim = 1000;

// Static variables for BotPu class
bool BotPu::initialized = false; // Tracks if static data structures are initialized

// Counters for different card/hand encodings
int BotPu::cnt5 = 0, BotPu::cnt4 = 0, BotPu::cnt3 = 0, BotPu::cnt_hand = 0;

// Mapping from hand id to hand values (2 cards)
int** BotPu::id_to_hand = new int*[91];
// Mapping from hand values to hand id
int** BotPu::hand_to_id = new int*[13];

// Counterfactual Regret Minimization (CFR) tables for 5, 4, and 3 community cards
// These are 4D arrays: [player_num][handid][boardid][action]
int**** BotPu::cfr5 = new int***[7];
int**** BotPu::cfr4 = new int***[7];
int**** BotPu::cfr3 = new int***[7];

// Mapping from id to 5, 4, 3 card board values
int** BotPu::id_to_card5 = new int*[6175];
int** BotPu::id_to_card4 = new int*[1820];
int** BotPu::id_to_card3 = new int*[455];

// Mapping from 5, 4, 3 card values to id
int***** BotPu::card_to_id5 = new int****[13];
int**** BotPu::card_to_id4 = new int***[13];
int*** BotPu::card_to_id3 = new int**[13];

// Helper arrays for counting cards and tracking suits
int cnt_card[13];         // Number of each card value present (0-12)
bool card_suit[13][4];    // For each card value, which suits are present

// Constructor for BotPu, initializes all static data structures only once
BotPu::BotPu(const std::string& name) : Bot(name, 12) {
    // Only initialize static data once
    if(initialized == false) {
        // Initialize CFR tables for 5-card boards
        for(int i = 0; i < 7; i++){
            cfr5[i] = new int**[91];
            for(int j = 0; j < 91; j++) {
                cfr5[i][j] = new int*[6175];
                for(int k = 0; k < 6175; k++) {
                    cfr5[i][j][k] = new int[3];
                    for(int h = 0; h < 3; h++)
                        cfr5[i][j][k][h] = 0; // Initialize regrets to 0
                }
            }
        }
        // Initialize CFR tables for 4-card boards
        for(int i = 0; i < 7; i++){
            cfr4[i] = new int**[91];
            for(int j = 0; j < 91; j++) {
                cfr4[i][j] = new int*[1820];
                for(int k = 0; k < 1820; k++) {
                    cfr4[i][j][k] = new int[3];
                    for(int h = 0; h < 3; h++)
                        cfr4[i][j][k][h] = 0;
                }
            }
        }
        // Initialize CFR tables for 3-card boards
        for(int i = 0; i < 7; i++){
            cfr3[i] = new int**[91];
            for(int j = 0; j < 91; j++) {
                cfr3[i][j] = new int*[455];
                for(int k = 0; k < 455; k++) {
                    cfr3[i][j][k] = new int[3];
                    for(int h = 0; h < 3; h++)
                        cfr3[i][j][k][h] = 0;
                }
            }
        }
        // Initialize hand id to hand value mapping
        for(int i = 0; i < 91; i++)
            id_to_hand[i] = new int[2];
        // Initialize hand value to hand id mapping
        for(int i = 0; i < 13; i++) {
            hand_to_id[i] = new int[13];
            for(int j = i; j < 13; j++) {
                id_to_hand[cnt_hand][0] = i;
                id_to_hand[cnt_hand][1] = j;
                hand_to_id[i][j] = cnt_hand;
                cnt_hand++;
            }
        }
        // Initialize id to 5-card board mapping
        for(int i = 0; i < 6175; i++)
            id_to_card5[i] = new int[5];
        // Initialize id to 4-card board mapping
        for(int i = 0; i < 1820; i++)
            id_to_card4[i] = new int[4];
        // Initialize id to 3-card board mapping
        for(int i = 0; i < 455; i++)
            id_to_card3[i] = new int[3];
        // Initialize 5-card board value to id mapping
        for(int i = 0; i < 13; i++) {
            card_to_id5[i] = new int***[13];
            for(int j = 0; j < 13; j++) {
                card_to_id5[i][j] = new int**[13];
                for(int k = 0; k < 13; k++) {
                    card_to_id5[i][j][k] = new int*[13];
                    for(int l = 0; l < 13; l++)
                        card_to_id5[i][j][k][l] = new int[13];
                }
            }
        }
        // Initialize 4-card board value to id mapping
        for(int i = 0; i < 13; i++) {
            card_to_id4[i] = new int**[13];
            for(int j = 0; j < 13; j++) {
                card_to_id4[i][j] = new int*[13];
                for(int k = 0; k < 13; k++)
                    card_to_id4[i][j][k] = new int[13];
            }
        }
        // Initialize 3-card board value to id mapping
        for(int i = 0; i < 13; i++) {
            card_to_id3[i] = new int*[13];
            for(int j = 0; j < 13; j++)
                card_to_id3[i][j] = new int[13];
        }
        // Fill in the 5-card board value to id and id to value mapping
        for(int i = 0; i < 13; i++)
            for(int j = i; j < 13; j++)
                for(int k = j; k < 13; k++)
                    for(int l = k; l < 13; l++)
                        for(int h = std::max(i + 1, l); h < 13; h++) {
                            card_to_id5[i][j][k][l][h] = cnt5;
                            id_to_card5[cnt5][0] = i;
                            id_to_card5[cnt5][1] = j;
                            id_to_card5[cnt5][2] = k;
                            id_to_card5[cnt5][3] = l;
                            id_to_card5[cnt5][4] = h;
                            cnt5++;
                        }
        // Fill in the 4-card board value to id and id to value mapping
        for(int i = 0; i < 13; i++)
            for(int j = i; j < 13; j++)
                for(int k = j; k < 13; k++)
                    for(int l = k; l < 13; l++) {
                        card_to_id4[i][j][k][l] = cnt4;
                        id_to_card4[cnt4][0] = i;
                        id_to_card4[cnt4][1] = j;
                        id_to_card4[cnt4][2] = k;
                        id_to_card4[cnt4][3] = l;
                        cnt4++;
                    }
        // Fill in the 3-card board value to id and id to value mapping
        for(int i = 0; i < 13; i++)
            for(int j = i; j < 13; j++)
                for(int k = j; k < 13; k++) {
                    card_to_id3[i][j][k] = cnt3;
                    id_to_card3[cnt3][0] = i;
                    id_to_card3[cnt3][1] = j;
                    id_to_card3[cnt3][2] = k;
                    cnt3++;
                }
        // Mark as initialized so this block doesn't run again
        initialized = true;
    }
}

// Generate a random float between 0 and 1
float rand_float() {
    std::random_device r;
    std::mt19937 gen(r());
    std::uniform_real_distribution<> uniform_dist(0.0, 1.0);
    return uniform_dist(gen);
}

// Generate a random integer between a and b (inclusive)
int rand_int(int a, int b) {
    std::random_device r;
    std::mt19937 gen(r());
    std::uniform_int_distribution<int> distribute(a, b);
    return distribute(gen);
}

// Get the action for 5-card board using CFR table
// Returns 0 (call), 1 (raise), or 2 (fold)
int BotPu::get_cfr5(int player_num, int handid, int riverid) {
    // If all regrets are zero, default to call
    if(cfr5[player_num][handid][riverid][0] == 0 && cfr5[player_num][handid][riverid][1] == 0 && cfr5[player_num][handid][riverid][2] == 0)
        return 0;
    // If all regrets are negative or zero, pick the largest (least negative) action
    if(cfr5[player_num][handid][riverid][0] <= 0 && cfr5[player_num][handid][riverid][1] <= 0 && cfr5[player_num][handid][riverid][2] <= 0) {
        if(cfr5[player_num][handid][riverid][0] >= cfr5[player_num][handid][riverid][1] && cfr5[player_num][handid][riverid][0] >= cfr5[player_num][handid][riverid][2])
            return 0;
        if(cfr5[player_num][handid][riverid][1] >= cfr5[player_num][handid][riverid][2])
            return 1;
        return 2;
    }
    // Otherwise, normalize regrets to probabilities and sample an action
    int cfr5_norm[3];
    for(int i = 0; i < 3; i++)
        cfr5_norm[i] = std::max(0, cfr5[player_num][handid][riverid][i]);
    float choice_dist[3];
    for(int i = 0; i < 3; i++)
        choice_dist[i] = 1.0 * cfr5_norm[i] / (1.0 * cfr5_norm[0] + cfr5_norm[1] + cfr5_norm[2]);
    float percentage = rand_float();
    if(percentage - eps <= choice_dist[0])
        return 0; // call
    else if(percentage - eps <= choice_dist[0] + choice_dist[1])
        return 1; // raise
    else
        return 2; // fold
}

// Get the action for 4-card board using CFR table
int BotPu::get_cfr4(int player_num, int handid, int riverid) {
    // Same logic as get_cfr5, but for 4-card boards
    if(cfr4[player_num][handid][riverid][0] == 0 && cfr4[player_num][handid][riverid][1] == 0 && cfr4[player_num][handid][riverid][2] == 0)
        return 0;
    if(cfr4[player_num][handid][riverid][0] <= 0 && cfr4[player_num][handid][riverid][1] <= 0 && cfr4[player_num][handid][riverid][2] <= 0) {
        if(cfr4[player_num][handid][riverid][0] >= cfr4[player_num][handid][riverid][1] && cfr4[player_num][handid][riverid][0] >= cfr4[player_num][handid][riverid][2])
            return 0;
        if(cfr4[player_num][handid][riverid][1] >= cfr4[player_num][handid][riverid][2])
            return 1;
        return 2;
    }
    int cfr4_norm[3];
    for(int i = 0; i < 3; i++)
        cfr4_norm[i] = std::max(0, cfr4[player_num][handid][riverid][i]);
    float choice_dist[3];
    for(int i = 0; i < 3; i++)
        choice_dist[i] = 1.0 * cfr4_norm[i] / (1.0 * cfr4_norm[0] + cfr4_norm[1] + cfr4_norm[2]);
    float percentage = rand_float();
    if(percentage - eps <= choice_dist[0])
        return 0;
    else if(percentage - eps <= choice_dist[0] + choice_dist[1])
        return 1;
    else
        return 2;
}

// Get the action for 3-card board using CFR table
int BotPu::get_cfr3(int player_num, int handid, int riverid) {
    // Same logic as get_cfr5, but for 3-card boards
    if(cfr3[player_num][handid][riverid][0] == 0 && cfr3[player_num][handid][riverid][1] == 0 && cfr3[player_num][handid][riverid][2] == 0)
        return 0;
    if(cfr3[player_num][handid][riverid][0] <= 0 && cfr3[player_num][handid][riverid][1] <= 0 && cfr3[player_num][handid][riverid][2] <= 0) {
        if(cfr3[player_num][handid][riverid][0] >= cfr3[player_num][handid][riverid][1] && cfr3[player_num][handid][riverid][0] >= cfr3[player_num][handid][riverid][2])
            return 0;
        if(cfr3[player_num][handid][riverid][1] >= cfr3[player_num][handid][riverid][2])
            return 1;
        return 2;
    }
    int cfr3_norm[3];
    for(int i = 0; i < 3; i++)
        cfr3_norm[i] = std::max(0, cfr3[player_num][handid][riverid][i]);
    float choice_dist[3];
    for(int i = 0; i < 3; i++)
        choice_dist[i] = 1.0 * cfr3_norm[i] / (1.0 * cfr3_norm[0] + cfr3_norm[1] + cfr3_norm[2]);
    float percentage = rand_float();
    if(percentage - eps <= choice_dist[0])
        return 0;
    else if(percentage - eps <= choice_dist[0] + choice_dist[1])
        return 1;
    else
        return 2;
}

// Main action function for the bot, called each time the bot must act
void BotPu::Action(){
    // Determine the current round (number of community cards)
    int round = tableInfo.communityCards.size();

    // --- Preflop (no community cards) ---
    if(round == 0) {
        // Estimate winning probability using simulation
        std::vector<float> probability = Winning_Probability(tableInfo, hand, tableInfo.player_num, 10000);
        float prob_not_lose = probability[0] + probability[1]; // Probability of not losing
        float factor = 0.8 + rand_float() / 2.5; // Add some randomness to the threshold
        float lim = (1.0 / tableInfo.player_num) * factor; // Minimum threshold to call/raise
        if(prob_not_lose > 2.0)
            raise_bet(tableInfo.BBValue); // If very strong, raise
        else if(prob_not_lose >= lim)
            call_bet(); // If decent, call
        else
            fold_bet(); // Otherwise, fold
    }

    // Arrays to store each player's hand and suit information
    int player_suit[8][2], player_hand[8][2], player_handid[8];
    bool folded[8]; // Tracks if each player is folded

    // Get this bot's own hand and encode it
    std::vector<Card> hand_self = getHand();
    player_hand[0][0]= hand_self[0].getValue() - 2;
    player_hand[0][1] = hand_self[1].getValue() - 2;
    player_suit[0][0] = (int) hand_self[0].getSuit();
    player_suit[0][1] = (int) hand_self[1].getSuit();
    // Ensure hand is sorted for consistency
    if(player_hand[0][0] > player_hand[0][1]) {
        std::swap(player_hand[0][0], player_hand[0][1]);
        std::swap(player_suit[0][0], player_suit[0][1]);
    }
    // Get the hand id for this bot's hand
    player_handid[0] = hand_to_id[player_hand[0][0]][player_hand[0][1]];

    // --- Flop (3 community cards) ---
    if(round == 3) {
        int card_num[5]; // To store the values of the 5 community cards (will be filled later)
        // Get the values of the 3 flop cards
        for(int i = 0; i < 3; i++)
            card_num[i] = tableInfo.communityCards[i].getValue() - 2;
        std::sort(card_num, card_num + 3); // Sort for consistency
        // Get the id for the 3-card board
        int cardid1 = card_to_id3[card_num[0]][card_num[1]][card_num[2]];

        // Run CFR learning for a number of iterations
        for(int _ = 0; _ < iter_lim; _++) {
            // If regrets get too large, stop learning to avoid overflow
            if(abs(cfr3[tableInfo.player_num - 2][player_handid[0]][cardid1][0]) > 500000000 ||
                abs(cfr3[tableInfo.player_num - 2][player_handid[0]][cardid1][1]) > 500000000 ||
                abs(cfr3[tableInfo.player_num - 2][player_handid[0]][cardid1][2]) > 500000000)
                break;

            // Reset folded status for all players
            for(int i = 0; i < tableInfo.player_num; i++)
                folded[i] = false;

            // Reset card counts and suit usage
            for(int i = 0; i < 13; i++) {
                cnt_card[i] = 0;
                for(int j = 0; j < 4; j++)
                    card_suit[i][j] = false;
            }
            // Mark this bot's hand as used
            cnt_card[player_hand[0][0]]++;
            cnt_card[player_hand[0][1]]++;
            card_suit[getHand()[0].getValue() - 2][int(getHand()[0].getSuit())] = true;
            card_suit[getHand()[1].getValue() - 2][int(getHand()[1].getSuit())] = true;
            // Mark community cards as used
            for(Card card : tableInfo.communityCards) {
                cnt_card[card.getValue() - 2]++;
                card_suit[card.getValue() - 2][int(card.getSuit())] = true;
            }
            // Copy the community cards for simulation
            std::vector<Card> community = tableInfo.communityCards;

            // --- Simulate turn card (4th community card) ---
            int value1, suit1;
            // Randomly pick a value for the turn card that is not already used up
            while(true) {
                int x = rand_int(0, 12);
                if(cnt_card[x] == 4)
                    continue;
                value1 = x;
                cnt_card[x]++;
                break;
            }
            // Randomly pick a suit for the turn card that is not already used
            while(true) {
                int s = rand_int(0, 3);
                if(card_suit[value1][s])
                    continue;
                suit1 = s;
                card_suit[value1][s] = true;
                break;
            }
            card_num[3] = value1;
            community.push_back(Card((Suit) suit1, value1 + 2));
            std::sort(card_num, card_num + 4);
            // Get the id for the 4-card board
            int cardid2 = card_to_id4[card_num[0]][card_num[1]][card_num[2]][card_num[3]];

            // --- Simulate river card (5th community card) ---
            int value2, suit2;
            // Randomly pick a value for the river card that is not already used up
            while(true) {
                int x = rand_int(0, 12);
                if(cnt_card[x] == 4)
                    continue;
                value2 = x;
                cnt_card[x]++;
                break;
            }
            // Randomly pick a suit for the river card that is not already used
            while(true) {
                int s = rand_int(0, 3);
                if(card_suit[value2][s])
                    continue;
                suit2 = s;
                card_suit[value2][s] = true;
                break;
            }
            card_num[4] = value2;
            community.push_back(Card((Suit) suit2, value2 + 2));
            std::sort(card_num, card_num + 5);
            // Get the id for the 5-card board
            int cardid3 = card_to_id5[card_num[0]][card_num[1]][card_num[2]][card_num[3]][card_num[4]];

            // --- Assign random hands to all other players (simulate opponents) ---
            for(int i = 1; i < tableInfo.player_num; i++) {
                while(true) {
                    int handid = rand_int(0, 90);
                    int cardV1 = id_to_hand[handid][0];
                    int cardV2 = id_to_hand[handid][1];
                    // Make sure not to use up all cards of a value
                    if(cnt_card[cardV1] == 4 || cnt_card[cardV2] == 4)
                        continue;
                    // If both cards are the same, make sure not to use up all but one
                    if(cardV1 == cardV2 && cnt_card[cardV1] == 3)
                        continue;
                    player_handid[i] = handid;
                    player_hand[i][0] = cardV1, player_hand[i][1] = cardV2;
                    cnt_card[cardV1]++;
                    cnt_card[cardV2]++;
                    break;
                }
            }
            // Assign random suits to each opponent's hand, ensuring no duplicates
            for(int i = 1; i < tableInfo.player_num; i++) {
                while(true) {
                    int suit = rand_int(0, 3);
                    if(card_suit[player_hand[i][0]][suit])
                        continue;
                    card_suit[player_hand[i][0]][suit] = true;
                    player_suit[i][0] = suit;
                    break;
                }
                while(true) {
                    int suit = rand_int(0, 3);
                    if(card_suit[player_hand[i][1]][suit])
                        continue;
                    card_suit[player_hand[i][1]][suit] = true;
                    player_suit[i][1] = suit;
                    break;
                }
            }
            // Build each player's full hand (2 cards)
            std::vector<Card> playerHand[8];
            for(int i = 0; i < tableInfo.player_num; i++) {
                playerHand[i].clear();
                playerHand[i].push_back(Card(Suit (player_suit[i][0]), player_hand[i][0] + 2));
                playerHand[i].push_back(Card(Suit (player_suit[i][1]), player_hand[i][1] + 2));
            }

            // --- Simulate actions for all players at each stage using CFR ---
            int player_action1[8], player_action2[8], player_action3[8];
            // Flop actions (3 community cards)
            for(int i = 1; i < tableInfo.player_num; i++)
                player_action1[i] = get_cfr3(tableInfo.player_num - 2, player_handid[i], cardid1);
            // Turn actions (4 community cards)
            for(int i = 0; i < tableInfo.player_num; i++)
                player_action2[i] = get_cfr4(tableInfo.player_num - 2, player_handid[i], cardid2);
            // River actions (5 community cards)
            for(int i = 0; i < tableInfo.player_num; i++)
                player_action3[i] = get_cfr5(tableInfo.player_num - 2, player_handid[i], cardid3);

            // Mark players as folded if they folded or are already out
            for(int i = 1; i < tableInfo.player_num; i++) {
                if(tableInfo.playerInfo[i].isFold)
                    folded[i] = true;
                if(player_action1[i] == 2)
                    folded[i] = true;
            }

            // --- Calculate gains for each possible action ---
            int gain[3];
            // If you fold, you lose your bet
            gain[2] = - int ((tableInfo.playerInfo[tableInfo.current_player].bet) / tableInfo.BBValue);

            // Count how many players folded or raised at each stage
            int cnt_folded1 = 0, cnt_raised1 = 0;
            for(int i = 1; i < tableInfo.player_num; i++) {
                if(folded[i]) {
                    cnt_folded1++;
                    continue;
                }
                if(player_action1[i] == 1)
                    cnt_raised1++;
            }
            int cnt_notfolded1 = tableInfo.player_num - cnt_folded1;

            // Mark players as folded if they folded on the turn
            for(int i = 1; i < tableInfo.player_num; i++) {
                if(player_action2[i] == 2)
                    folded[i] = true;
            }
            int cnt_folded2 = 0, cnt_raised2 = 0;
            for(int i = 0; i < tableInfo.player_num; i++) {
                if(folded[i]) {
                    cnt_folded2++;
                    continue;
                }
                if(player_action2[i] == 1)
                    cnt_raised2++;
            }
            int cnt_notfolded2 = tableInfo.player_num - cnt_folded2;

            // Mark players as folded if they folded on the river
            for(int i = 0; i < tableInfo.player_num; i++) {
                if(player_action3[i] == 2)
                    folded[i] = true;
            }
            int cnt_folded3 = 0, cnt_raised3 = 0;
            for(int i = 0; i < tableInfo.player_num; i++) {
                if(folded[i]) {
                    cnt_folded3++;
                    continue;
                }
                if(player_action3[i] == 1)
                    cnt_raised3++;
            }
            int cnt_notfolded3 = tableInfo.player_num - cnt_folded3;

            // If this bot folds on the turn, calculate loss
            if(player_action2[0] == 2) {
                gain[0] = - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue + cnt_raised1);
                gain[1] = - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue + cnt_raised1 + 1);
            }
            // If this bot folds on the river, calculate loss
            else if(player_action3[0] == 2) {
                gain[0] = - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue + cnt_raised1 + cnt_raised2);
                gain[1] = - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue + cnt_raised1 + 1 + cnt_raised2);
            }
            // Otherwise, showdown: determine if this bot wins and split pot if needed
            else {
                std::vector<int> notFolded;
                notFolded.clear();
                notFolded.push_back(0); // Always include this bot
                bool win0;
                int cnt_winner = 0;
                // Collect all players who have not folded
                for(int i = 1; i < tableInfo.player_num; i++)
                    if(!folded[i])
                        notFolded.push_back(i);
                // For each not-folded player, check if they win
                for(int i : notFolded) {
                    std::vector<Card> firstvect = playerHand[i];
                    firstvect.insert(firstvect.end(), community.begin(), community.end());
                    PokerHand firstHand(firstvect);
                    bool win = true;
                    for(int j : notFolded) {
                        if(j == i)
                            continue;
                        std::vector<Card> secondvect = playerHand[j];
                        secondvect.insert(secondvect.end(), community.begin(), community.end());
                        PokerHand secondHand(secondvect);
                        if(compare_hands(firstHand, secondHand) == 2) {
                            win = false;
                            break;
                        }
                    }
                    if(win == true)
                        cnt_winner++;
                    if(i == 0)
                        win0 = win;
                }
                // If this bot does not win, calculate loss
                if(win0 == false) {
                    gain[0] = - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue + cnt_raised1 + cnt_raised2 + cnt_raised3);
                    gain[1] = - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue + cnt_raised1 + 1 + cnt_raised2 + cnt_raised3);
                }
                // If this bot wins, calculate gain (split pot if needed)
                else {
                    gain[0] = (cnt_raised1 * cnt_notfolded1 + cnt_raised2 * cnt_notfolded2 + cnt_raised3 * cnt_notfolded3 + tableInfo.pot) / cnt_winner
                              - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue) - cnt_raised1 - cnt_raised2 - cnt_raised3;
                    gain[1] = ((cnt_raised1 + 1) * cnt_notfolded1 + cnt_raised2 * cnt_notfolded2 + cnt_raised3 * cnt_notfolded3 + tableInfo.pot) / cnt_winner
                              - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue) - cnt_raised1 - 1 - cnt_raised2 - cnt_raised3;
                }
            }
            // Update regrets for this bot's flop action
            int choice = get_cfr3(tableInfo.player_num - 2, player_handid[0], cardid1);
            for(int i = 0; i < 3; i++) {
                if(i == choice)
                    continue;
                cfr3[tableInfo.player_num - 2][player_handid[0]][cardid1][i] += (gain[i] - gain[choice]);
            }
        }
        // After learning, pick the best action for this situation
        int choice = get_cfr3(tableInfo.player_num - 2, player_handid[0], cardid1);
        if(choice == 0)
            call_bet();
        else if(choice == 1)
            raise_bet(tableInfo.BBValue);
        else
            fold_bet();
    }

    // --- Turn (4 community cards) ---
    if(round == 4) {
        int card_num[5];
        // Get the values of the 4 community cards
        for(int i = 0; i < 4; i++)
            card_num[i] = tableInfo.communityCards[i].getValue() - 2;
        std::sort(card_num, card_num + 4);
        // Get the id for the 4-card board
        int cardid = card_to_id4[card_num[0]][card_num[1]][card_num[2]][card_num[3]];

        // Run CFR learning for a number of iterations
        for(int _ = 0; _ < iter_lim; _++) {
            // If regrets get too large, stop learning to avoid overflow
            if(abs(cfr4[tableInfo.player_num - 2][player_handid[0]][cardid][0]) > 500000000 ||
                abs(cfr4[tableInfo.player_num - 2][player_handid[0]][cardid][1]) > 500000000 ||
                abs(cfr4[tableInfo.player_num - 2][player_handid[0]][cardid][2]) > 500000000)
                break;

            // Reset folded status for all players
            for(int i = 0; i < tableInfo.player_num; i++)
                folded[i] = false;

            // Reset card counts and suit usage
            for(int i = 0; i < 13; i++) {
                cnt_card[i] = 0;
                for(int j = 0; j < 4; j++)
                    card_suit[i][j] = false;
            }
            // Mark this bot's hand as used
            cnt_card[player_hand[0][0]]++;
            cnt_card[player_hand[0][1]]++;
            card_suit[getHand()[0].getValue() - 2][int(getHand()[0].getSuit())] = true;
            card_suit[getHand()[1].getValue() - 2][int(getHand()[1].getSuit())] = true;
            // Mark community cards as used
            for(Card card : tableInfo.communityCards) {
                cnt_card[card.getValue() - 2]++;
                card_suit[card.getValue() - 2][int(card.getSuit())] = true;
            }
            // Copy the community cards for simulation
            std::vector<Card> community = tableInfo.communityCards;

            // --- Simulate river card (5th community card) ---
            int value, suit;
            // Randomly pick a value for the river card that is not already used up
            while(true) {
                int x = rand_int(0, 12);
                if(cnt_card[x] == 4)
                    continue;
                value = x;
                cnt_card[x]++;
                break;
            }
            // Randomly pick a suit for the river card that is not already used
            while(true) {
                int s = rand_int(0, 3);
                if(card_suit[value][s])
                    continue;
                suit = s;
                card_suit[value][s] = true;
                break;
            }
            card_num[4] = value;
            community.push_back(Card((Suit) suit, value + 2));
            std::sort(card_num, card_num + 5);
            // Get the id for the 5-card board
            int cardid2 = card_to_id5[card_num[0]][card_num[1]][card_num[2]][card_num[3]][card_num[4]];

            // --- Assign random hands to all other players (simulate opponents) ---
            for(int i = 1; i < tableInfo.player_num; i++) {
                while(true) {
                    int handid = rand_int(0, 90);
                    int cardV1 = id_to_hand[handid][0];
                    int cardV2 = id_to_hand[handid][1];
                    // Make sure not to use up all cards of a value
                    if(cnt_card[cardV1] == 4 || cnt_card[cardV2] == 4)
                        continue;
                    // If both cards are the same, make sure not to use up all but one
                    if(cardV1 == cardV2 && cnt_card[cardV1] == 3)
                        continue;
                    player_handid[i] = handid;
                    player_hand[i][0] = cardV1, player_hand[i][1] = cardV2;
                    cnt_card[cardV1]++;
                    cnt_card[cardV2]++;
                    break;
                }
            }
            // Assign random suits to each opponent's hand, ensuring no duplicates
            for(int i = 1; i < tableInfo.player_num; i++) {
                while(true) {
                    int suit = rand_int(0, 3);
                    if(card_suit[player_hand[i][0]][suit])
                        continue;
                    card_suit[player_hand[i][0]][suit] = true;
                    player_suit[i][0] = suit;
                    break;
                }
                while(true) {
                    int suit = rand_int(0, 3);
                    if(card_suit[player_hand[i][1]][suit])
                        continue;
                    card_suit[player_hand[i][1]][suit] = true;
                    player_suit[i][1] = suit;
                    break;
                }
            }
            // Build each player's full hand (2 cards)
            std::vector<Card> playerHand[8];
            for(int i = 0; i < tableInfo.player_num; i++) {
                playerHand[i].clear();
                playerHand[i].push_back(Card(Suit (player_suit[i][0]), player_hand[i][0] + 2));
                playerHand[i].push_back(Card(Suit (player_suit[i][1]), player_hand[i][1] + 2));
            }

            // --- Simulate actions for all players at each stage using CFR ---
            int player_action1[8], player_action2[8];
            // Turn actions (4 community cards)
            for(int i = 1; i < tableInfo.player_num; i++)
                player_action1[i] = get_cfr4(tableInfo.player_num - 2, player_handid[i], cardid);
            // River actions (5 community cards)
            for(int i = 0; i < tableInfo.player_num; i++)
                player_action2[i] = get_cfr5(tableInfo.player_num - 2, player_handid[i], cardid2);

            // Mark players as folded if they folded or are already out
            for(int i = 1; i < tableInfo.player_num; i++) {
                if(tableInfo.playerInfo[i].isFold)
                    folded[i] = true;
                if(player_action1[i] == 2)
                    folded[i] = true;
            }

            // --- Calculate gains for each possible action ---
            int gain[3];
            // If you fold, you lose your bet
            gain[2] = - int ((tableInfo.playerInfo[tableInfo.current_player].bet) / tableInfo.BBValue);

            // Count how many players folded or raised at each stage
            int cnt_folded1 = 0, cnt_raised1 = 0;
            for(int i = 1; i < tableInfo.player_num; i++) {
                if(folded[i]) {
                    cnt_folded1++;
                    continue;
                }
                if(player_action1[i] == 1)
                    cnt_raised1++;
            }
            int cnt_notfolded1 = tableInfo.player_num - cnt_folded1;

            // If this bot folds on the river, calculate loss
            if(player_action2[0] == 2) {
                gain[0] = - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue + cnt_raised1);
                gain[1] = - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue + cnt_raised1 + 1);
            }
            // Otherwise, showdown: determine if this bot wins and split pot if needed
            else {
                // Mark players as folded if they folded on the river
                for(int i = 0; i < tableInfo.player_num; i++) {
                    if(player_action2[i] == 2)
                        folded[i] = true;
                }
                int cnt_folded2 = 0, cnt_raised2 = 0;
                for(int i = 0; i < tableInfo.player_num; i++) {
                    if(folded[i]) {
                        cnt_folded2++;
                        continue;
                    }
                    if(player_action2[i] == 1)
                        cnt_raised2++;
                }
                int cnt_notfolded2 = tableInfo.player_num - cnt_folded2;

                std::vector<int> notFolded;
                notFolded.clear();
                notFolded.push_back(0); // Always include this bot
                bool win0;
                int cnt_winner = 0;
                // Collect all players who have not folded
                for(int i = 1; i < tableInfo.player_num; i++)
                    if(!folded[i])
                        notFolded.push_back(i);
                // For each not-folded player, check if they win
                for(int i : notFolded) {
                    std::vector<Card> firstvect = playerHand[i];
                    firstvect.insert(firstvect.end(), community.begin(), community.end());
                    PokerHand firstHand(firstvect);
                    bool win = true;
                    for(int j : notFolded) {
                        if(j == i)
                            continue;
                        std::vector<Card> secondvect = playerHand[j];
                        secondvect.insert(secondvect.end(), community.begin(), community.end());
                        PokerHand secondHand(secondvect);
                        if(compare_hands(firstHand, secondHand) == 2) {
                            win = false;
                            break;
                        }
                    }
                    if(win == true)
                        cnt_winner++;
                    if(i == 0)
                        win0 = win;
                }
                // If this bot does not win, calculate loss
                if(win0 == false) {
                    gain[0] = - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue + cnt_raised1 + cnt_raised2);
                    gain[1] = - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue + cnt_raised1 + 1 + cnt_raised2);
                }
                // If this bot wins, calculate gain (split pot if needed)
                else {
                    gain[0] = (cnt_raised1 * cnt_notfolded1 + cnt_raised2 * cnt_notfolded2 + tableInfo.pot / tableInfo.BBValue) / cnt_winner
                              - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue) - cnt_raised1 - cnt_raised2;
                    gain[1] = ((cnt_raised1 + 1) * cnt_notfolded1 + cnt_raised2 * cnt_notfolded2 + tableInfo.pot / tableInfo.BBValue) / cnt_winner
                              - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue) - cnt_raised1 - cnt_raised2 - 1;
                }
                // Update regrets for this bot's turn action
                int choice = get_cfr4(tableInfo.player_num - 2, player_handid[0], cardid);
                for(int i = 0; i < 3; i++) {
                    if(i == choice)
                        continue;
                    cfr4[tableInfo.player_num - 2][player_handid[0]][cardid][i] += (gain[i] - gain[choice]);
                }
            }
        }
        // After learning, pick the best action for this situation
        int choice = get_cfr4(tableInfo.player_num - 2, player_handid[0], cardid);
        if(choice == 0)
            call_bet();
        else if(choice == 1)
            raise_bet(tableInfo.BBValue);
        else
            fold_bet();
    }

    // --- River (5 community cards) ---
    if(round == 5) {
        int card_num[5];
        // Get the values of the 5 community cards
        for(int i = 0; i < 5; i++)
            card_num[i] = tableInfo.communityCards[i].getValue() - 2;
        std::sort(card_num, card_num + 5);
        // Get the id for the 5-card board
        int cardid = card_to_id5[card_num[0]][card_num[1]][card_num[2]][card_num[3]][card_num[4]];

        // Run CFR learning for a number of iterations
        for(int _ = 0; _ < iter_lim; _++) {
            // If regrets get too large, stop learning to avoid overflow
            if(abs(cfr5[tableInfo.player_num - 2][player_handid[0]][cardid][0]) > 500000000 ||
                abs(cfr5[tableInfo.player_num - 2][player_handid[0]][cardid][1]) > 500000000 ||
                abs(cfr5[tableInfo.player_num - 2][player_handid[0]][cardid][2]) > 500000000)
                break;

            // Reset folded status for all players
            for(int i = 0; i < tableInfo.player_num; i++)
                folded[i] = false;

            // Reset card counts and suit usage
            for(int i = 0; i < 13; i++) {
                cnt_card[i] = 0;
                for(int j = 0; j < 4; j++)
                    card_suit[i][j] = false;
            }
            // Mark this bot's hand as used
            cnt_card[player_hand[0][0]]++;
            cnt_card[player_hand[0][1]]++;
            card_suit[getHand()[0].getValue() - 2][int(getHand()[0].getSuit())] = true;
            card_suit[getHand()[1].getValue() - 2][int(getHand()[1].getSuit())] = true;
            // Mark community cards as used
            for(Card card : tableInfo.communityCards) {
                cnt_card[card.getValue() - 2]++;
                card_suit[card.getValue() - 2][int(card.getSuit())] = true;
            }

            // --- Assign random hands to all other players (simulate opponents) ---
            for(int i = 1; i < tableInfo.player_num; i++) {
                while(true) {
                    int handid = rand_int(0, 90);
                    int cardV1 = id_to_hand[handid][0];
                    int cardV2 = id_to_hand[handid][1];
                    // Make sure not to use up all cards of a value
                    if(cnt_card[cardV1] == 4 || cnt_card[cardV2] == 4)
                        continue;
                    // If both cards are the same, make sure not to use up all but one
                    if(cardV1 == cardV2 && cnt_card[cardV1] == 3)
                        continue;
                    player_handid[i] = handid;
                    player_hand[i][0] = cardV1, player_hand[i][1] = cardV2;
                    cnt_card[cardV1]++;
                    cnt_card[cardV2]++;
                    break;
                }
            }
            // Assign random suits to each opponent's hand, ensuring no duplicates
            for(int i = 1; i < tableInfo.player_num; i++) {
                while(true) {
                    int suit = rand_int(0, 3);
                    if(card_suit[player_hand[i][0]][suit])
                        continue;
                    card_suit[player_hand[i][0]][suit] = true;
                    player_suit[i][0] = suit;
                    break;
                }
                while(true) {
                    int suit = rand_int(0, 3);
                    if(card_suit[player_hand[i][1]][suit])
                        continue;
                    card_suit[player_hand[i][1]][suit] = true;
                    player_suit[i][1] = suit;
                    break;
                }
            }
            // Build each player's full hand (2 cards)
            std::vector<Card> playerHand[8];
            for(int i = 0; i < tableInfo.player_num; i++) {
                playerHand[i].clear();
                playerHand[i].push_back(Card(Suit (player_suit[i][0]), player_hand[i][0] + 2));
                playerHand[i].push_back(Card(Suit (player_suit[i][1]), player_hand[i][1] + 2));
            }

            // --- Simulate actions for all players at river using CFR ---
            int player_action[8];
            for(int i = 1; i < tableInfo.player_num; i++) {
                if(tableInfo.playerInfo[i].isFold)
                    continue;
                player_action[i] = get_cfr5(tableInfo.player_num - 2, player_handid[i], cardid);
            }
            // Mark players as folded if they folded or are already out
            for(int i = 1; i < tableInfo.player_num; i++) {
                if(tableInfo.playerInfo[i].isFold)
                    folded[i] = true;
                if(player_action[i] == 2)
                    folded[i] = true;
            }

            // --- Showdown: determine if this bot wins and split pot if needed ---
            std::vector<int> notFolded;
            notFolded.clear();
            notFolded.push_back(0); // Always include this bot
            bool win0;
            int cnt_winner = 0;
            // Collect all players who have not folded
            for(int i = 1; i < tableInfo.player_num; i++)
                if(!folded[i])
                    notFolded.push_back(i);
            // For each not-folded player, check if they win
            for(int i : notFolded) {
                std::vector<Card> firstvect = playerHand[i];
                firstvect.insert(firstvect.end(), tableInfo.communityCards.begin(), tableInfo.communityCards.end());
                PokerHand firstHand(firstvect);
                bool win = true;
                for(int j : notFolded) {
                    if(j == i)
                        continue;
                    std::vector<Card> secondvect = playerHand[j];
                    secondvect.insert(secondvect.end(), tableInfo.communityCards.begin(), tableInfo.communityCards.end());
                    PokerHand secondHand(secondvect);
                    if(compare_hands(firstHand, secondHand) == 2) {
                        win = false;
                        break;
                    }
                }
                if(win == true)
                    cnt_winner++;
                if(i == 0)
                    win0 = win;
            }
            // --- Calculate gains for each possible action ---
            int gain[3];
            // If you fold, you lose your bet
            gain[2] = - int ((tableInfo.playerInfo[tableInfo.current_player].bet) / tableInfo.BBValue);

            // Count how many players folded or raised at river
            int cnt_folded = 0, cnt_raised = 0;
            for(int i = 1; i < tableInfo.player_num; i++) {
                if(folded[i]) {
                    cnt_folded++;
                    continue;
                }
                if(player_action[i] == 1)
                    cnt_raised++;
            }
            int cnt_notfolded = tableInfo.player_num - cnt_folded;

            // If this bot wins, calculate gain (split pot if needed)
            if(win0) {
                gain[0] = (cnt_raised * cnt_notfolded + tableInfo.pot / tableInfo.BBValue) / cnt_winner
                          - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue) - cnt_raised;
                gain[1] = ((cnt_raised + 1) * cnt_notfolded + tableInfo.pot / tableInfo.BBValue) / cnt_winner
                          - (tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue) - cnt_raised - 1;
            }
            // If this bot does not win, calculate loss
            else {
                gain[0] = - (cnt_raised + tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue);
                gain[1] = - (cnt_raised + 1 + tableInfo.playerInfo[tableInfo.current_player].bet / tableInfo.BBValue);
            }
            // Update regrets for this bot's river action
            int choice = get_cfr5(tableInfo.player_num - 2, player_handid[0], cardid);
            for(int i = 0; i < 3; i++) {
                if(i == choice)
                    continue;
                cfr5[tableInfo.player_num - 2][player_handid[0]][cardid][i] += (gain[i] - gain[choice]);
            }
        }
        // After learning, pick the best action for this situation
        int choice = get_cfr5(tableInfo.player_num - 2, player_handid[0], cardid);
        if(choice == 0)
            call_bet();
        else if(choice == 1)
            raise_bet(tableInfo.BBValue);
        else
            fold_bet();
    }
}

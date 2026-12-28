// The names of movements, shots and answers. A name is known by its sum (name_sum, a CRC-32 of the letters), so that comparing two is comparing
// numbers. tools/match/check_names.py works the sums out again.
#ifndef GAME_NAMES_H
#define GAME_NAMES_H

#define NAME_AD 0xE264C9FAu                    // Ad
#define NAME_BACKSTEPS 0x2041CB84u             // Backsteps
#define NAME_BAD 0xBA667F1Bu                   // Bad
#define NAME_BASELINE 0x0F6FB110u              // Baseline
#define NAME_DEFAULT 0x2CE33943u               // Default
#define NAME_DEUCE 0x469B09ADu                 // Deuce
#define NAME_DIVE 0x3689AB7Eu                  // Dive
#define NAME_DROP_SHOT 0x990377A5u             // DropShot
#define NAME_EFFORT 0xEF823202u                // Effort
#define NAME_END_OF_MATCH 0x4A4FA42Eu          // EndOfMatch
#define NAME_END_OF_POINT 0x87B1920Fu          // EndOfPoint
#define NAME_EOP 0x959A9407u                   // EOP
#define NAME_EOPF_RUSTRATION_GRUNT 0xDA6877C2u // EOPFRustrationGrunt
#define NAME_EOP_VICTORY_GRUNT 0xD4905279u     // EOPVictoryGrunt
#define NAME_EVENT_RACKET 0x3B9AD22Eu          // EventRacket
#define NAME_FATALITY 0xC78C8F06u              // Fatality
#define NAME_FH 0x9FFD33DEu                    // FH
#define NAME_FLAT 0xF578057Au                  // Flat
#define NAME_FLAT_BAD_REACH 0xB2B40919u        // FlatBadReach
#define NAME_FLAT_FINESSE 0xB0043514u          // FlatFinesse
#define NAME_FLAT_FOLLOW_NET 0x1EB396F9u       // FlatFollowNet
#define NAME_FLAT_GOOD_REACH 0x0698037Du       // FlatGoodReach
#define NAME_FLAT_POWER 0xDDDE0AE8u            // FlatPower
#define NAME_FLAT_RETURN 0xDFEFA2A6u           // FlatReturn
#define NAME_FLAT_TOO_LATE 0x26A57333u         // FlatTooLate
#define NAME_FRONT 0x3F3A4DF2u                 // Front
#define NAME_FRONT_LEFT 0x1DB77BADu            // FrontLeft
#define NAME_FRONT_RIGHT 0x5FA393B7u           // FrontRight
#define NAME_GOOD 0xCCB6E1ACu                  // Good
#define NAME_HEAVY_STOMP 0x9FF498EFu           // HeavyStomp
#define NAME_HIGH 0x51374B6Bu                  // High
#define NAME_INSIDE_OUT 0xBD8EA388u            // InsideOut
#define NAME_INSTANT_ROCKET 0x82E4BF1Au        // InstantRocket
#define NAME_IN_NET 0x7DDEC718u                // InNet
#define NAME_IN_POSITIONING 0x323E2CF5u        // InPositioning
#define NAME_IS1Y0 0x17C6BFE3u                 // Is1y0
#define NAME_IS_PERFECT 0x07F0DF25u            // IsPerfect
#define NAME_JOG 0xB3FF5297u                   // Jog
#define NAME_LET 0xC9238771u                   // Let
#define NAME_LOW 0xAAC53E41u                   // Low
#define NAME_MEDIUM 0xC1DF4081u                // Medium
#define NAME_MEN 0x3583143Cu                   // Men
#define NAME_MISS 0xC222A5E0u                  // Miss
#define NAME_NO 0xF22E0CBDu                    // No
#define NAME_NONE 0xDFA2AFF1u                  // None
#define NAME_NORMAL 0x26296DD2u                // Normal
#define NAME_PAM__SWING_ANIMATION__ANIMATION_DB__ROT_Y_BASIC_TRANSITION                                                          \
    0x82047F82u // Pam::SwingAnimation::AnimationDB::RotY_BasicTransition
#define NAME_PAM__SWING_ANIMATION__ANIMATION_DB__ROT_Y_JOG_TYPE 0x490B9918u // Pam::SwingAnimation::AnimationDB::RotY_JogType
#define NAME_PAM__SWING_ANIMATION__ANIMATION_DB__ROT_Y_NONE 0xAD11D5A1u     // Pam::SwingAnimation::AnimationDB::RotY_None
#define NAME_POISONED_SLICES 0x55568E39u                                    // PoisonedSlices
#define NAME_PREPARATION 0x7F6C2523u                                        // Preparation
#define NAME_PROPERTIES 0xC89E3217u                                         // Properties
#define NAME_RACKET_SMASH 0x6CB36FD3u                                       // RacketSmash
#define NAME_RUSH 0x550171D1u                                               // Rush
#define NAME_SLICE 0xFC6F57A1u                                              // Slice
#define NAME_SLICE_FOLLOW_NET 0x1A944E2Eu                                   // SliceFollowNet
#define NAME_SLICE_RETURN 0x27DA8648u                                       // SliceReturn
#define NAME_SLIDE 0xB32EC166u                                              // Slide
#define NAME_SMASH 0x7EB30F90u                                              // Smash
#define NAME_SPECTACULAR_VOLLEYS 0x1E8D4F10u                                // SpectacularVolleys
#define NAME_STOMP 0x9E119D06u                                              // Stomp
#define NAME_MOVE_TO_NET 0x8CAE3D42u                                        // MoveToNet
#define NAME_YES 0x4DAA7349u                                                // Yes
#define NAME_SWING_CATEGORY 0xAD4BA1ABu                                     // SwingCategory
#define NAME_TOO_LATE 0x466A207Eu                                           // TooLate
#define NAME_TOO_SOON 0x7A6A58AFu                                           // TooSoon
#define NAME_TOP_SPIN 0xD9FA1B37u                                           // TopSpin
#define NAME_VERY_BAD 0x555267AAu                                           // VeryBad
#define NAME_VERY_GOOD 0x703F56AEu                                          // VeryGood
#define NAME_VOLLEY 0x71198650u                                             // Volley
#define NAME_VOLLEY_FORWARD 0x7D633A62u                                     // VolleyForward
#define NAME_VOLLEY_POWER 0xBFB9D8C0u                                       // VolleyPower
#define NAME_VOLLEY_REFLEX 0xF2885BA2u                                      // VolleyReflex
#define NAME_VOLLEY_SPECTACULAR 0x1DE220E2u                                 // VolleySpectacular
#define NAME_VOLLEY_STANDARD 0xB70A03F3u                                    // VolleyStandard
#define NAME_WOMEN 0xDDDB885Du                                              // Women
#define NAME_WOOD 0x9CAFB633u                                               // Wood
#define NAME_WOOD_UP_COMPLIANT 0x150DA21Du                                  // WoodUpCompliant

// These were found by putting the original's words together until the sum agreed (2026-12-24). With some hundred million tries a wrong one can
// agree by chance, so only those are here that also say what the code does with them.
#define NAME_1H 0xFF83DCEFu                         // 1H
#define NAME_2H 0xD4AE8F2Cu                         // 2H
#define NAME_AI_STYLE_ALL_ROUNDER 0xEA55DBACu       // AIStyle_AllRounder
#define NAME_AI_STYLE_BASELINE_ATTACKER 0xC3E11A56u // AIStyle_BaselineAttacker
#define NAME_AI_STYLE_SERVE_AND_VOLLEY 0x8C1C3A3Bu  // AIStyle_ServeAndVolley
#define NAME_BACKSTEPS_BACK 0x912FA212u             // Backsteps_Back
#define NAME_BAD_REACHABILITY_HIGH 0x60D5B606u      // BadReachabilityHigh
#define NAME_BAD_TIMING 0xD00AC582u                 // BadTiming
#define NAME_BH 0xFB91F6DAu                         // BH
#define NAME_BOTH 0x5BE8962Fu                       // Both
#define NAME_CLAY 0xBC1789F5u                       // Clay
#define NAME_CUSTOM 0xF22813ADu                     // Custom
#define NAME_CYCLE_IN 0x89CBBE88u                   // Cycle_In
#define NAME_CYCLE_OUT 0xCB3B2D2Cu                  // Cycle_Out
#define NAME_FAR_POS 0x4A720766u                    // FarPos
#define NAME_FAULT 0x5E11F1A7u                      // Fault
#define NAME_FLAT_POWERFUL 0x992258DCu              // FlatPowerful
#define NAME_GOOD_REACHABILITY_HIGH 0x693616C3u     // GoodReachabilityHigh
#define NAME_IDLE 0x7C161A2Bu                       // Idle
#define NAME_IDLE_VOLLEY 0x2994504Eu                // Idle_Volley
#define NAME_IS_FAST_BALL 0xFE98362Eu               // IsFastBall
#define NAME_LOB_FINESSE 0x3BBFDFCCu                // LobFinesse
#define NAME_LOB_MEDIUM 0xBB50EA44u                 // LobMedium
#define NAME_LOB_POWERFUL 0x11A1B9D0u               // LobPowerful
#define NAME_LOOK_AT_BALL 0xA4AAC6D8u               // LookAt_Ball
#define NAME_LOOK_AT_OFF 0xD32429A6u                // LookAt_Off
#define NAME_MOVES_SERVE_START 0x13F624D9u          // MovesServeStart
#define NAME_NEGATIVE 0xD6FE8128u                   // Negative
#define NAME_ON_BODY 0x3310ABA6u                    // OnBody
#define NAME_POSITIVE 0xB388F633u                   // Positive
#define NAME_SERVE_ADVANCED_FLAT 0xA010111Fu        // Serve_AdvancedFlat
#define NAME_SERVE_ADVANCED_SLICE 0xC1E2AA62u       // Serve_AdvancedSlice
#define NAME_SERVE_ADVANCED_TOP_SPIN 0xFA212C96u    // Serve_AdvancedTopSpin
#define NAME_SERVE_BALL_BOUNCE 0x1863AB33u          // Serve_BallBounce
#define NAME_SERVE_FLAT_POWERFUL 0x26EB8042u        // Serve_FlatPowerful
#define NAME_SERVE_SLICE_POWERFUL 0x72D4EDC1u       // Serve_SlicePowerful
#define NAME_SERVE_THROW 0x6559F6F7u                // Serve_Throw
#define NAME_SIDESTEPS 0xB7B2D9FDu                  // Sidesteps
#define NAME_SKILL_REQUIRED 0xC42EF3FEu             // SkillRequired
#define NAME_SLICE_POWERFUL 0x65DC9A5Au             // SlicePowerful
#define NAME_SPLIT_STEPS_COMPLIANT 0xE2695DAEu      // SplitStepsCompliant
#define NAME_START_ANIMATION 0xF32D7DF5u            // StartAnimation
#define NAME_TOP_SPIN_POWERFUL 0x4B121FA5u          // TopSpinPowerful

// The sums of names that are lost. The words are ours, for what the code does with them.
#define LOST_BASELINE_DEFENDER 0x824EC12Eu // a style of the computer, beside AIStyle_BaselineAttacker

#endif

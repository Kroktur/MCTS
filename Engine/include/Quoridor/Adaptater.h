#pragma once


#include <array>
#include <iostream>
#include <istream>
#include <string>
#include <sstream>
#include <algorithm>
#include <chrono>
#include "Quoridor/Rules.h"
#include "MCTS/Mcts.h"
#include<memory>


namespace AI21::Quoridor
{
    /**
     * @brief Adapts the Quoridor game implementation to an external interface.
     *
     * Handles communication through input and output streams, translates
     * between external instructions and internal game moves, and manages
     * the MCTS tree used to select moves.
     */
    struct Adapter
    {
    public:
        /** @brief Clock type used for measuring elapsed time. */
        using clock_type = KTR::chrono::Clock<KTR::chrono::native_clock_type::high_resolution>;
        /**
         * @brief Runs the adapter's main execution loop.
         *
         * Handles the interaction between the game interface and the
         * internal game logic.
         */
        void Run();
    private:
        /** @brief Time margin reserved when managing the available computation time. */
        static constexpr long long MARGIN = 30;
        /**
         * @brief Represents an instruction exchanged with the external interface.
         *
         * Stores the instruction type and its associated board coordinates.
         */
        struct Instruction
        {
            /** @brief Instruction type identifier. */
            char c;
            /** @brief Board coordinates associated with the instruction. */
            uint8_t x, y;
        };
        /**
         * @brief Reads an instruction from an input stream.
         *
         * @param stream Stream from which the instruction is read.
         * @return The decoded instruction.
         */
        static Instruction Received(std::istream& stream);
        /**
         * @brief Sends an instruction to the external interface.
         *
         * @param i Instruction to send.
         */
        static void Send(const Instruction& i);
        /**
         * @brief Converts an internal game move into an external instruction.
         *
         * @param move Encoded internal game move.
         * @return Corresponding external instruction.
         */
        static Instruction ToInstruction(std::uint64_t move);
        /**
         * @brief Selects and returns a move within the given time budget.
         *
         * @param duration Available duration for move selection.
         * @return Instruction representing the selected move.
         */
        Instruction play(KTR::duration::milli_seconds_type<> duration) const;
        /**
         * @brief Initializes a game session.
         *
         * @param id Identifier associated with the current player or session.
         * @param thread Number of threads available for computation.
         * @param budget Computation budget.
         */
        void Start(int id, int thread, int budget);
        /**
         * @brief Converts an external instruction into an internal game move.
         *
         * @param i Instruction to convert.
         * @return Encoded internal game move.
         */
        static std::uint64_t ToGameMove(const Instruction& i);
        /**
         * @brief Processes an opponent's move.
         *
         * @param instruction Instruction representing the opponent's move.
         * @param budget Computation budget associated with the update.
         */
        void EnemyMoving(const Instruction& instruction, int budget) const;
    private:
        /** @brief MCTS tree used to represent and explore the game states. */
        std::unique_ptr<AI21::mcts::NodeTree<AI21::Quoridor::QuoridorGameState>> m_tree = nullptr;

    };

}

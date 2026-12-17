#pragma once

#include <iostream>
#include <bitset>
#include <vector>
#include <cstdint>

namespace AI21::Quoridor
{
    /**
     * @brief Provides breadth-first search utilities for the Quoridor board.
     *
     * Contains helper functions to evaluate movement constraints, explore
     * neighboring cells, find paths to a player's goal, and calculate
     * distances across the board.
     */
    struct BFS
    {
        /**
         * @brief Checks whether movement downward is blocked by a horizontal wall.
         *
         * @param x Horizontal coordinate of the current cell.
         * @param y Vertical coordinate of the current cell.
         * @param horizontalWalls Bitset describing the horizontal wall positions.
         * @return True if movement downward is blocked.
         */
        static bool BlockedDown(int x, int y, const std::bitset<64>& horizontalWalls);

        /**
         * @brief Checks whether movement upward is blocked by a horizontal wall.
         *
         * @param x Horizontal coordinate of the current cell.
         * @param y Vertical coordinate of the current cell.
         * @param horizontalWalls Bitset describing the horizontal wall positions.
         * @return True if movement upward is blocked.
         */
        static bool BlockedUp(int x, int y, const std::bitset<64>& horizontalWalls);

        /**
         * @brief Checks whether movement to the right is blocked by a vertical wall.
         *
         * @param x Horizontal coordinate of the current cell.
         * @param y Vertical coordinate of the current cell.
         * @param verticalWalls Bitset describing the vertical wall positions.
         * @return True if movement to the right is blocked.
         */
        static bool BlockedRight(int x, int y, const std::bitset<64>& verticalWalls);

        /**
         * @brief Checks whether movement to the left is blocked by a vertical wall.
         *
         * @param x Horizontal coordinate of the current cell.
         * @param y Vertical coordinate of the current cell.
         * @param verticalWalls Bitset describing the vertical wall positions.
         * @return True if movement to the left is blocked.
         */
        static bool BlockedLeft(int x, int y, const std::bitset<64>& verticalWalls);

        /**
         * @brief Adds a neighboring cell to the BFS traversal.
         *
         * Updates the visited set, traversal queue, and parent information
         * for the newly discovered neighbor.
         *
         * @param current Index of the current cell.
         * @param neighbor Index of the neighboring cell.
         * @param visited Bitset tracking cells that have already been visited.
         * @param grid Array used as the BFS traversal queue.
         * @param end Index marking the end of the queue.
         * @param parent Array storing the parent of each discovered cell.
         */
        static void AddNeighbor(uint8_t current, uint8_t neighbor, std::bitset<81>& visited, uint8_t grid[], uint8_t& end, uint8_t parent[]);

        /**
         * @brief Searches for a path from a pawn position to its goal row.
         *
         * Performs a breadth-first search while respecting the horizontal
         * and vertical walls present on the board.
         *
         * @param pawnPos Starting position of the pawn.
         * @param goalY Target row of the pawn.
         * @param horizontalWalls Bitset describing the horizontal wall positions.
         * @param verticalWalls Bitset describing the vertical wall positions.
         * @param path Vector receiving the path found by the search.
         * @return True if a path to the goal exists, false otherwise.
         */
        static bool HasPath(uint8_t pawnPos, uint8_t goalY, const std::bitset<64>& horizontalWalls, const std::bitset<64>& verticalWalls, std::vector<uint8_t>& path);

        /**
         * @brief Computes the distance from every board cell to a goal row.
         *
         * Stores the resulting distances in the provided array.
         *
         * @param goalY Target row.
         * @param h Bitset describing horizontal wall positions.
         * @param v Bitset describing vertical wall positions.
         * @param dist Array receiving the distance for each board cell.
         */
        static void DistanceMap(std::uint8_t goalY, const std::bitset<64>& h, const std::bitset<64>& v, std::uint8_t dist[81]);

        /**
         * @brief Computes the shortest distance from a pawn to its goal row.
         *
         * @param pawnPos Starting position of the pawn.
         * @param goalY Target row.
         * @param h Bitset describing horizontal wall positions.
         * @param v Bitset describing vertical wall positions.
         * @return Shortest path distance to the goal.
         */
        static int DistanceToGoal(std::uint8_t pawnPos, std::uint8_t goalY, const std::bitset<64>& h, const std::bitset<64>& v);
    };
}
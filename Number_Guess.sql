-- Create Database
CREATE DATABASE IF NOT EXISTS number_guessing_db;
USE number_guessing_db;

-- Create Table
CREATE TABLE IF NOT EXISTS game_scores (
    player_name VARCHAR(50),
    difficulty VARCHAR(20),
    max_range INT,
    secret_number INT,
    attempts INT,
    status VARCHAR(10)
);

-- View Table Structure
SHOW TABLES;
DESCRIBE game_scores;

-- View All Records
SELECT * FROM game_scores;

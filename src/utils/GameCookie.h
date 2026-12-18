#pragma once

#include "../platform/CHGamePlatform.h"
#include "Constants.h"
#include "Enums.h"


// The original kept its settings and statistics in a Pokitto cookie. On
// CHGame they are a save:: record in flash. saveCookie() only marks it
// changed: flush() writes it, between gfx_wait() and the flush
// (LeWord_CH.ino), so the game can call saveCookie() wherever the original
// did.

class GameCookie {

	public:

		static constexpr uint32_t Magic = save::magic("LeWd");
		static constexpr uint8_t Version = 1;

		uint8_t initialised;
		uint8_t track;
		GameMode gameMode;
		SoundSettings sfx;

		uint16_t gamesWon_EN = 0;
		uint16_t gamesPlayed_EN = 0;
		uint16_t currentStreak_EN = 0;
		uint16_t maxStreak_EN = 0;
		uint16_t distribution_EN[6] = { 0, 0, 0, 0, 0, 0 };

		uint16_t gamesWon_FR = 0;
		uint16_t gamesPlayed_FR = 0;
		uint16_t currentStreak_FR = 0;
		uint16_t maxStreak_FR = 0;
		uint16_t distribution_FR[6] = { 0, 0, 0, 0, 0, 0 };

	private:

		static bool dirty;

	public:

		void load() {

			if (!save::load(Magic, Version, *this) || this->initialised != COOKIE_INITIALISED || this->track > 2) {
				this->initialise();
			}
			else {
				dirty = false;
			}

		}

		void saveCookie() {

			dirty = true;

		}

		void flush() {

			if (dirty) {
				save::store(Magic, Version, *this);
				dirty = false;
			}

		}

		void initialise() {

			this->initialised = COOKIE_INITIALISED;
			this->track = 0;
			this->gameMode = GameMode::English;
			this->sfx = SoundSettings::Both;

			this->initialise(GameMode::English);
			this->initialise(GameMode::French);

		}

		// Clears one language's statistics (held B on the statistics).
		void initialise(GameMode gameMode) {

			switch (gameMode) {

				case GameMode::English:

					this->gamesWon_EN = 0;
					this->gamesPlayed_EN = 0;
					this->currentStreak_EN = 0;
					this->maxStreak_EN = 0;

					for (uint8_t i = 0; i < 6; i++) {
						this->distribution_EN[i] = 0;
					}

					break;

				case GameMode::French:

					this->gamesWon_FR = 0;
					this->gamesPlayed_FR = 0;
					this->currentStreak_FR = 0;
					this->maxStreak_FR = 0;

					for (uint8_t i = 0; i < 6; i++) {
						this->distribution_FR[i] = 0;
					}

					break;

			}

			this->saveCookie();

		}

		void increaseCorrectWords(GameMode gameMode, uint8_t numberOfGuesses) {

			if (gameMode == GameMode::English) {

				this->gamesWon_EN++;
				this->gamesPlayed_EN++;
				this->currentStreak_EN++;
				this->distribution_EN[numberOfGuesses]++;
				if (this->currentStreak_EN > this->maxStreak_EN) this->maxStreak_EN = this->currentStreak_EN;

			}
			else {

				this->gamesWon_FR++;
				this->gamesPlayed_FR++;
				this->currentStreak_FR++;
				this->distribution_FR[numberOfGuesses]++;
				if (this->currentStreak_FR > this->maxStreak_FR) this->maxStreak_FR = this->currentStreak_FR;

			}

			this->saveCookie();

		}

		void resetWiningStreak(GameMode gameMode) {

			if (gameMode == GameMode::English) {

				this->gamesPlayed_EN++;
				this->currentStreak_EN = 0;

			}
			else {

				this->gamesPlayed_FR++;
				this->currentStreak_FR = 0;

			}

			this->saveCookie();

		}

		void setMode(GameMode gameMode) {

			this->gameMode = gameMode;
			this->saveCookie();

		}

		const uint16_t *distribution(GameMode gameMode) const {

			return gameMode == GameMode::English ? this->distribution_EN : this->distribution_FR;

		}

		// A row's bar on the second page of the statistics: 0 - 90 pixels.
		uint8_t getPercent(GameMode gameMode, uint8_t val) const {

			const uint16_t *d = this->distribution(gameMode);
			uint16_t high = 0;

			for (uint8_t i = 0; i < 6; i++) {
				if (d[i] > high) high = d[i];
			}

			if (high == 0) return 0;

			return (uint32_t)d[val] * 90 / high;

		}

		uint16_t getPercentVal(GameMode gameMode, uint8_t val) const {

			return this->distribution(gameMode)[val];

		}

};

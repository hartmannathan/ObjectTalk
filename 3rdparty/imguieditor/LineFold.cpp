//	TextEditor - A syntax highlighting text editor for Dear ImGui.
//	Copyright (c) 2024-2026 Johan A. Goossens. All rights reserved.
//
//	This work is licensed under the terms of the MIT license.
//	For a copy, see <https://opensource.org/licenses/MIT>.


//
//	Include files
//

#include "TextEditor.h"


//
//	TextEditor::LineFold::update
//

bool TextEditor::LineFold::update(const Config& config, Document& document, const Bracketeer& bracketeer, const BlockMeister& blockMeister) {
	// force update after previous (un)fold request
	if (forceUpdate) {
		forceUpdate = false;
		updated = true;
	}

	// see if configuration changed
	if (lineFolding != config.lineFolding) {
		lineFolding = config.lineFolding;

		if (!lineFolding) {
			// line folding is turned off, clear list and reset all lines
			clear();

			for (auto& line : document) {
				line.foldingState = FoldingState::visible;
			}
		}

		updated = true;
	}

	// see if bracket or block layout changed
	if (bracketeer.isUpdated() || blockMeister.isUpdated()) {
		updated = true;
	}

	// (re)build list of folding opportunities (if feature is on and updates have occurred)
	if (lineFolding && updated) {
		clear();
		processBrackets(document, bracketeer);
		processBlocks(document, blockMeister);
		processComments(document);

		std::sort(begin(), end(), [](const Fold& lhs, const Fold& rhs) {
			return lhs.start < rhs.start;
		});

		// try to preserve old folding state
		std::unordered_set<size_t> previouslyFolded;

		for (const auto& fold : *this) {
			if (document[fold.start].foldingState == FoldingState::folded) {
				previouslyFolded.insert(fold.start);
			}
		}

		// apply new folding state to lines in document
		for (auto& line : document) {
			line.foldingState = FoldingState::visible;
		}

		for (const auto& fold : *this) {
			if (previouslyFolded.find(fold.start) != previouslyFolded.end()) {
				document[fold.start].foldingState = FoldingState::folded;

				for (size_t i = fold.start + 1; i <= fold.end; i++) {
					document[i].foldingState = FoldingState::hidden;
				}

			} else if (document[fold.start].foldingState != FoldingState::hidden) {
				document[fold.start].foldingState = FoldingState::foldable;
			}
		}
	}

	return updated;
}


//
//	TextEditor::LineFold::foldAroundLine
//

void TextEditor::LineFold::foldAroundLine(Document& document, size_t line) {
	auto lineToFold = invalidLine;

	for (const auto& fold : *this) {
		if (line > fold.start && line <= fold.end) {
			if (document[fold.start].foldingState == FoldingState::foldable) {
				lineToFold = fold.start;
			}
		}
	}

	if (lineToFold != invalidLine) {
		document[line].foldingState = FoldingState::folded;
		forceUpdate = true;
	}
}


//
//	TextEditor::LineFold::unfoldAroundLine
//

void TextEditor::LineFold::unfoldAroundLine(Document& document, size_t line) {
	for (const auto& fold : *this) {
		if (line > fold.start && line <= fold.end) {
			if (document[fold.start].foldingState == FoldingState::folded) {
				document[fold.start].foldingState = FoldingState::foldable;
				forceUpdate = true;
			}
		}
	}
}


//
//	TextEditor::LineFold::toggleAtLine
//

void TextEditor::LineFold::toggleAtLine(Document& document, size_t lineNo) {
	auto& line = document[lineNo];
	const auto state = line.foldingState;

	if (state == FoldingState::foldable) {
		line.foldingState = FoldingState::folded;

		for (const auto& fold : *this) {
			if (fold.start == lineNo) {
				for (size_t i = fold.start + 1; i <= fold.end; i++) {
					document[i].foldingState = FoldingState::hidden;
				}
			}
		}

		forceUpdate = true;

	} else if (state == FoldingState::folded) {
		line.foldingState = FoldingState::foldable;

		for (const auto& fold : *this) {
			if (fold.start == lineNo) {
				for (size_t i = fold.start + 1; i <= fold.end; i++) {
					document[i].foldingState = FoldingState::visible;
				}
			}
		}

		forceUpdate = true;
	}
}


//
//	TextEditor::LineFold::unfoldAll
//

void TextEditor::LineFold::unfoldAll(Document& document) {
	for (const auto& fold : *this) {
		if (document[fold.start].foldingState == FoldingState::folded) {
			document[fold.start].foldingState = FoldingState::foldable;
			forceUpdate = true;
		}
	}
}


//
//	TextEditor::LineFold::processBrackets
//

void TextEditor::LineFold::processBrackets(const Document& document, const Bracketeer& bracketeer) {
	for (auto& bracketPair : bracketeer) {
		// see if bracket end is at end of line
		auto end = bracketPair.end;
		const auto& line = document[end.line];
		const auto size = line.size();
		bool isAtEnd = true;

		for (auto i = end.index + 1; isAtEnd && i < size; i++) {
			if (!TextEditor::CodePoint::isWhiteSpace(line[i].codepoint)) {
				isAtEnd = false;
			}
		}

		// if it isn't don't include last line in fold
		if (!isAtEnd && end.line > 0) {
			end.line--;
		}

		// brackets must at least be one line apart
		if (end.line - bracketPair.start.line >= 1) {
			emplace_back(bracketPair.start.line, end.line);
		}
	}
}


//
//	TextEditor::LineFold::processBlocks
//

void TextEditor::LineFold::processBlocks(const Document& document, const BlockMeister& blockMeister) {
	for (auto& block : blockMeister) {
		// see if block ends at end of line
		auto end = block.end;
		const auto& line = document[end.line];
		const auto size = line.size();
		bool isAtEnd = true;

		for (auto i = end.index; isAtEnd && i < size; i++) {
			if (!TextEditor::CodePoint::isWhiteSpace(line[i].codepoint)) {
				isAtEnd = false;
			}
		}

		// if it isn't don't include last line in fold
		if (!isAtEnd && end.line > 0) {
			end.line--;
		}

		// block ends must at least be one line apart
		if (end.line - block.start.line >= 1) {
			emplace_back(block.start.line, end.line);
		}
	}
}


//
//	TextEditor::LineFold::processComments
//

void TextEditor::LineFold::processComments(const Document& document) {
	static auto isDocumentationLine = [](const Line& line) {
		auto result = false;

		if (line.empty()) {
			result = TextEditor::lineStateInComment(line.state);

		} else {
			auto i = line.begin();
			auto end = line.end();

			while (i < end && TextEditor::CodePoint::isWhiteSpace(i->codepoint)) {
				i++;
			}

			if (i < end && i->color == TextEditor::Color::comment) {
				while (i < end && i->color == TextEditor::Color::comment) {
					i++;
				}

				if (i == end) {
					result = true;
				}
			}
		}

		return result;
	};

	size_t i = 0;
	size_t end = document.size();

	while (i < end) {
		if (isDocumentationLine(document[i])) {
			auto j = i + 1;

			while (j < end && isDocumentationLine(document[j])) {
				j++;
			}

			if (j > i + 1) {
				emplace_back(i, j);
			}

			i = j;

		} else {
			i++;
		}
	}
}

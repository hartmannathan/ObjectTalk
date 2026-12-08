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

bool TextEditor::LineFold::update(const Config& config, Document& document, const Bracketeer& bracketeer) {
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

	// see if bracket layout changed
	if (bracketeer.isUpdated()) {
		updated = true;
	}

	// (re)build list of folding opportunities (if feature is on and updates have occurred)
	if (lineFolding && updated) {
		clear();
		processBrackets(bracketeer);
		processIndentation(document, config.language);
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

void TextEditor::LineFold::processBrackets(const Bracketeer& bracketeer) {
	for (auto& bracketPair : bracketeer) {
		// brackets must at least be one line apart
		if (bracketPair.end.line - bracketPair.start.line >= 1) {
			emplace_back(bracketPair.start.line, bracketPair.end.line);
		}
	}
}


//
//	TextEditor::LineFold::processIndentation
//

void TextEditor::LineFold::processIndentation(const Document& document, const Language* language) {
	// process blocks for languages that are indentation based
	if (language && language->indentationForBlocks) {
		for (size_t i = 0; i < document.size(); i++) {
			if (document[i].size()) {
				const auto currentIndent = document[i].indent;
				auto endLine = i;
				auto done = false;

				for (size_t j = i + 1; j < document.size() && !done; j++) {
					if (document[j].size()) {
						const auto nextIndent = document[j].indent;

						if (nextIndent > currentIndent) {
							endLine = j;

						} else {
							done = true;
						}
					}
				}

				if (endLine > i) {
					emplace_back(i, endLine);
				}
			}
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

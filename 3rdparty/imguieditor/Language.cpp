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
//	Include language definitions
//

#include "TextEditorLanguages.h"


//
//	TextEditor::SetLanguage
//

void TextEditor::SetLanguage(const Language* language) {
	config.language = language;
	document.setWordCodePointValidator(language ? language->isWord : nullptr);

	if (languageChangedCallback) {
		languageChangedCallback();
	}
}


//
//	TextEditor::RegisterLanguage
//

void TextEditor::RegisterLanguage(const std::string name, std::function<Language*()> creator, const std::vector<std::string> extensions) {
	// create new record
	auto index = builtinLanguages.size();
	builtinLanguages.emplace_back(LanguageRegistration{name, creator, extensions});

	// update indices
	builtinLanguageNameIndex[name] = index;

	for (auto& extension : extensions) {
		builtinLanguageExtensionIndex[extension] = index;
	}


	// update name list for fast access
	builtinLanguageNames.emplace_back(name);
	std::sort(builtinLanguageNames.begin(), builtinLanguageNames.end());
}


//
//	TextEditor::LookupLanguage
//

const TextEditor::Language* TextEditor::LookupLanguage(const std::string& name) {
	if (!languagesRegistered) {
		TextEditorLanguages::registerLanguages();
		languagesRegistered = true;
	}

	auto index = builtinLanguageNameIndex.find(name);

	if (index == builtinLanguageNameIndex.end()) {
		return nullptr;

	} else {
		auto& registration = builtinLanguages[index->second];
		auto language = registration.creator();

		if (language->name.empty()) {
			language->name = registration.name;
			language->extensions = registration.extensions;
		}

		return language;
	}
}


//
//	TextEditor::LookupLanguageByExtension
//

const TextEditor::Language* TextEditor::LookupLanguageByExtension(const std::string& extension) {
	if (!languagesRegistered) {
		TextEditorLanguages::registerLanguages();
		languagesRegistered = true;
	}

	auto index = builtinLanguageExtensionIndex.find(extension);

	if (index == builtinLanguageExtensionIndex.end()) {
		return nullptr;

	} else {
		auto& registration = builtinLanguages[index->second];
		auto language = registration.creator();

		if (language->name.empty()) {
			language->name = registration.name;
			language->extensions = registration.extensions;
		}

		return language;
	}
}


//
//	TextEditor::GetRegisteredLanguages
//

const std::vector<std::string> TextEditor::GetRegisteredLanguages() {
	if (!languagesRegistered) {
		TextEditorLanguages::registerLanguages();
		languagesRegistered = true;
	}

	return builtinLanguageNames;
}

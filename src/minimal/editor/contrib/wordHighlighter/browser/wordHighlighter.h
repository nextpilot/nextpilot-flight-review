// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/wordHighlighter/browser/wordHighlighter.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::wordHighlighter_browser_wordHighlighter {

struct IOccurenceAtPositionRequest;
struct IWordHighlighterQuery;
class OccurenceAtPositionRequest;
class SemanticOccurenceAtPositionRequest;
class MultiModelOccurenceRequest;
class WordHighlighter;
class WordHighlighterContribution;
class WordHighlightNavigationAction;
class NextWordHighlightAction;
class PrevWordHighlightAction;
class TriggerWordHighlightAction;

// 对位 wordHighlighter/browser/wordHighlighter.ts :46 function getOccurrencesAtPosition
inline std::any getOccurrencesAtPosition() { return {}; }

// 对位 wordHighlighter/browser/wordHighlighter.ts :91 function getOccurrencesAcrossMultipleModels
inline std::any getOccurrencesAcrossMultipleModels() { return {}; }

// 对位 wordHighlighter/browser/wordHighlighter.ts :109 interface IOccurenceAtPositionRequest
struct IOccurenceAtPositionRequest
{
    std::any result;
};

// 对位 wordHighlighter/browser/wordHighlighter.ts :115 interface IWordHighlighterQuery
struct IWordHighlighterQuery
{
    std::any modelInfo;
    std::any modelURI;
    std::any selection;
};

// 对位 wordHighlighter/browser/wordHighlighter.ts :122 class OccurenceAtPositionRequest
class OccurenceAtPositionRequest
{
public:
    std::any wordRange;
    std::any result;
    bool mergeProviders;
    std::any providers;
    std::vector<std::any> otherModels;
    std::any editor;
    std::any multiDocumentProviders;
    std::any model;
    std::any decorations;
    std::any textModelService;
    std::any codeEditorService;
    std::any configurationService;
    std::any logService;
    QString occurrencesHighlightEnablement;
    bool occurrencesHighlightFromAllProvidersEnablement;
    double occurrencesHighlightDelay;
    std::any workerRequestTokenId;
    std::any workerRequest;
    std::any workerRequestCompleted;
    std::any workerRequestValue;
    std::any lastCursorPositionChangeTime;
    std::any renderDecorationsTimer;
    std::any hasWordHighlights;
    bool ignorePositionChangeEvent;
    std::any runDelayer;
    std::any multiProviders;
    std::any contextKeyService;
    std::any lineNumber;
    std::any column;
    std::any modelInfo;
    std::any modelURI;
    std::any selection;
    std::any range;
    std::any options;
    std::any wordHighlighter;
    bool isNext;
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any weight;
};

// 对位 wordHighlighter/browser/wordHighlighter.ts :177 class SemanticOccurenceAtPositionRequest
class SemanticOccurenceAtPositionRequest
{
public:
    bool mergeProviders;
    std::any providers;
};

// 对位 wordHighlighter/browser/wordHighlighter.ts :198 class MultiModelOccurenceRequest
class MultiModelOccurenceRequest
{
public:
    std::any providers;
    std::vector<std::any> otherModels;
};

// 对位 wordHighlighter/browser/wordHighlighter.ts :234 class WordHighlighter
class WordHighlighter
{
public:
    std::any editor;
    std::any providers;
    std::any multiDocumentProviders;
    std::any model;
    std::any decorations;
    std::any textModelService;
    std::any codeEditorService;
    std::any configurationService;
    std::any logService;
    QString occurrencesHighlightEnablement;
    bool occurrencesHighlightFromAllProvidersEnablement;
    double occurrencesHighlightDelay;
    std::any workerRequestTokenId;
    std::any workerRequest;
    std::any workerRequestCompleted;
    std::any workerRequestValue;
    std::any lastCursorPositionChangeTime;
    std::any renderDecorationsTimer;
    std::any hasWordHighlights;
    bool ignorePositionChangeEvent;
    std::any runDelayer;
    std::any multiProviders;
    std::any contextKeyService;
    std::any lineNumber;
    std::any column;
    std::any modelInfo;
    std::any modelURI;
    std::any selection;
    std::any range;
    std::any options;
    std::any wordHighlighter;
    bool isNext;
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any weight;
};

// 对位 wordHighlighter/browser/wordHighlighter.ts :867 class WordHighlighterContribution
class WordHighlighterContribution
{
public:
    std::any wordHighlighter;
    std::any editor;
    bool isNext;
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any weight;
};

// 对位 wordHighlighter/browser/wordHighlighter.ts :946 class WordHighlightNavigationAction
class WordHighlightNavigationAction
{
public:
    bool isNext;
};

// 对位 wordHighlighter/browser/wordHighlighter.ts :969 class NextWordHighlightAction
class NextWordHighlightAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any weight;
};

// 对位 wordHighlighter/browser/wordHighlighter.ts :984 class PrevWordHighlightAction
class PrevWordHighlightAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any weight;
};

// 对位 wordHighlighter/browser/wordHighlighter.ts :999 class TriggerWordHighlightAction
class TriggerWordHighlightAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any weight;
};

} // namespace nextpilot::plotscope::editor::wordHighlighter_browser_wordHighlighter

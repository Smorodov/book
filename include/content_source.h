#pragma once
#include "story_types.h"
#include <memory>
#include <set>
#include <string>
#include <map>
#include <vector>
#include <queue>
#include <functional>

class ContentSource {
public:
    virtual ~ContentSource() = default;
    virtual std::map<int, StoryNode> loadStory() = 0;
    virtual std::vector<ResultInterpretation> loadResults() = 0;
    virtual StoryMetadata getMetadata() const = 0;
    virtual std::string getSourceName() const = 0;
    virtual bool validateReferences() = 0;
    virtual ScoreDimension getScoreDimension() const = 0;
    virtual std::vector<SyntaxError> validateSyntax() = 0;
    virtual bool fixWarnings() = 0;
    virtual std::vector<SyntaxError> validateUnreachableNodes() = 0;
    virtual std::vector<SyntaxError> detectCycles() = 0;
};

class UTF8MultiFileContentSource : public ContentSource {
private:
    std::string storyPath;
    std::string metadataFile;
    StoryMetadata metadata;
    std::map<int, StoryNode> storyNodes;
    std::map<std::pair<std::string, int>, StoryNode> storyNodesByFile;
    std::vector<ResultInterpretation> results;
    std::set<std::string> processedFiles;
    std::map<std::string, std::string> fileExtensions;
    ScoreDimension dimension;
    std::vector<SyntaxError> syntaxErrors;
    
    std::string getFileNameWithoutExt(const std::string& filename);
    std::pair<std::string, int> parseReference(const std::string& reference, const std::string& currentFile);
    std::string resolveFileReference(const std::string& reference);
    std::vector<std::string> splitLines(const std::string& text);
    std::string removeBOM(const std::string& content, const std::string& filename);
    std::string readFile(const std::string& filename);
    bool saveFileWithoutBOM(const std::string& filename, const std::string& content);
    std::vector<int> parseScoreVector(const std::string& scoreStr, int lineNum, 
                                       const std::string& filename, const std::string& context);
    std::map<std::pair<std::string, int>, StoryNode> parseStoryFile(const std::string& filename, 
                                                                      const std::string& fileContent);
    bool evaluateCondition(const std::string& condition, const std::vector<int>& scores);
    std::vector<ResultInterpretation> parseResultsFile(const std::string& filename, 
                                                         const std::string& fileContent);
    StoryMetadata loadMetadata(const std::string& filename);
    bool validateResultConditions();

public:
    UTF8MultiFileContentSource(const std::string& path);
    
    std::map<int, StoryNode> loadStory() override;
    std::vector<ResultInterpretation> loadResults() override;
    bool validateReferences() override;
    std::vector<SyntaxError> validateSyntax() override;
    bool fixWarnings() override;
    StoryMetadata getMetadata() const override;
    std::string getSourceName() const override;
    ScoreDimension getScoreDimension() const override;
    std::vector<SyntaxError> validateUnreachableNodes() override;
    std::vector<SyntaxError> detectCycles() override;
    
    StoryNode getResolvedNode(const std::string& file, int id);
    StoryNode getResolvedNode(int id);
    std::string interpretResults(const std::vector<int>& scores);
    void printAllErrors();
};
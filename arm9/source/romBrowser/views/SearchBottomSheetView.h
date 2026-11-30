#pragma once
#include <array>
#include "BottomSheetView.h"
#include "gui/views/Label2DView.h"

class IRomBrowserController;
class MaterialColorScheme;
class IFontRepository;

class SearchBottomSheetView : public BottomSheetView
{
    SHARED_ONLY(SearchBottomSheetView)

public:
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    void HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager) override;
    SharedPtr<View> MoveFocus(const SharedPtr<View>& currentFocus,
        FocusMoveDirection direction, View* source) override;

    void Focus(FocusManager& focusManager) override { focusManager.Focus(_queryLabel); }

protected:
    void Close() override;

private:
    static constexpr int KeyRowCount = 4;
    static constexpr int KeyColumnCount = 10;
    static constexpr int ActionRow = 4;
    static constexpr int TouchFlashDuration = 8;

    IRomBrowserController* _controller;
    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _queryLabel;
    SharedPtr<Label2DView> _helpLabel;
    std::array<SharedPtr<Label2DView>, KeyRowCount * KeyColumnCount> _keyLabels;
    std::array<SharedPtr<Label2DView>, 3> _actionLabels;
    char _query[64];
    int _selectedRow = 0;
    int _selectedColumn = 0;
    int _touchFlashRow = -1;
    int _touchFlashColumn = -1;
    int _touchFlashFrames = 0;

    SearchBottomSheetView(IRomBrowserController* controller,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    void AddCharacter(char value);
    void Backspace();
    void Clear();
    void Apply();
    void UpdateQueryLabel();
    void MoveSelection(int horizontal, int vertical);
    void ActivateSelected();
    void Activate(int row, int column);
    void FlashTouchedKey(int row, int column);
    int GetColumnCount(int row) const;
};

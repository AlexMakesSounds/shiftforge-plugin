#pragma once
#include <map>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "UiComponents.h"

// The whole UI is laid out at a fixed base size; the editor scales it (50 % .. 200 %).
class MainPanel : public juce::Component, public juce::DragAndDropContainer, private juce::Timer
{
public:
    static constexpr int kBaseW = 1380, kBaseH = 850;
    static constexpr float kMinScale = 0.5f, kMaxScale = 2.0f;
    static constexpr int kNumScales = 8;                        // 50, 75, 85, 100, 125, 150, 175, 200 %
    static float scaleStep (int i) { static const float s[kNumScales] = { 0.5f, 0.75f, 0.85f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f }; return s[juce::jlimit (0, kNumScales - 1, i)]; }
    // geometry of the module row (five re-orderable boxes, then the fixed output box)
    static constexpr int kMargin = 14, kRowY = 56, kModW = 224, kModH = 166, kModGap = 12, kOutW = 172;

    explicit MainPanel (ShiftForgeProcessor&);
    ~MainPanel() override { juce::Desktop::getInstance().removeGlobalMouseListener (&actionWatcher); stopTimer(); setLookAndFeel (nullptr); }

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;     // Cmd/Ctrl+Z undo, Cmd/Ctrl+Shift+Z or Ctrl+Y redo

    void setScaleDisplay (float scale);
    std::function<void (float)> onScale;

    // exposed for tests: programmatic equivalents of the mouse gestures
    void moveModule (int module, int toSlot);               // same as dragging a module box to a new position
    bool dropSource (int src, const juce::String& paramId);  // same as dropping a source chip on a knob
    sfui::Panel* getModulePanel (int module) { return modPanels[(size_t) module]; }

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob   { sfui::ModSlider slider; juce::Label label; std::unique_ptr<SliderAtt> att; };
    struct Combo  { juce::ComboBox box; std::unique_ptr<ComboAtt> att; };
    struct Toggle { sfui::LearnToggle button; std::unique_ptr<ButtonAtt> att; };
    struct Ctl    { juce::Component* comp; int paramIdx; };

    sfui::Panel* makePanel (juce::Component& parent);
    void addKnob   (juce::Component& parent, const juce::String& id, const juce::String& text);
    void addCombo  (juce::Component& parent, const juce::String& id);
    void addToggle (juce::Component& parent, const juce::String& id, const juce::String& text);
    void addBar    (juce::Component& parent, const juce::String& id);
    void addSlots  (juce::Component& parent, int src);
    void rebuildPresetMenu();
    void showSaveDialog();
    void registerCtl (juce::Component&, const juce::String& id);
    juce::Component& at (const juce::String& id) { return *byId.at (id); }
    std::atomic<float>* raw (const char* id) const { return processor.apvts.getRawParameterValue (id); }
    void placeKnobs (juce::Rectangle<int> r, std::initializer_list<const char*> ids, int cols = 0, int cellW = 0);
    void placeSlots (juce::Rectangle<int> r, int src, sfui::Panel& panel);
    void showLearnMenu (const Ctl&);
    void timerCallback() override;

    void layoutModule (int module);
    void layoutOutput();
    void layoutSource (int src);
    void layoutModules (bool animate);
    juce::Rectangle<int> slotRect (int slot) const { return { kMargin + slot * (kModW + kModGap), kRowY, kModW, kModH }; }
    void drawKnobMods (sfui::ModSlider&, juce::Graphics&, juce::Point<float> centre, float radius, float a0, float a1);
    void sourceDropped (int src, int paramIdx);
    void say (const juce::String& message);
    juce::Image makeChipImage (int src) const;
    void dragOperationStarted (const juce::DragAndDropTarget::SourceDetails&) override;
    void dragOperationEnded (const juce::DragAndDropTarget::SourceDetails&) override;

    // header logo (drawn in paint; the header controls are placed after it)
    static constexpr int kLogoX = 52;                   // after the anvil emblem
    static constexpr const char* kLogoText = "SHIFTFORGE";
    static constexpr const char* kBylineText = "by AMS";
    static constexpr int kBylineGap = 6;
    static constexpr const char* kVersionText = "v0.4.1";
    float logoWidth = 150.0f;
    float bylineWidth = 50.0f;
    juce::Rectangle<float> versionBadge() const;

    ShiftForgeProcessor& processor;
    sfui::SfLook look;
    std::vector<std::unique_ptr<Knob>>   knobs;
    std::vector<std::unique_ptr<Combo>>  combos;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::vector<std::unique_ptr<sfui::Panel>> panels;
    std::vector<std::unique_ptr<sfui::DragHandle>> handles;
    std::vector<Ctl> ctls;
    std::map<juce::String, juce::Component*> byId;
    std::map<juce::String, Knob*> knobById;

    std::array<sfui::Panel*, sf::kNumChain> modPanels {};
    std::array<sfui::DragHandle*, sf::kNumChain> modHandles {};
    std::array<std::unique_ptr<sfui::LockButton>, sf::kNumChain> lockButtons;
    std::array<sfui::Panel*, kNumSrc> srcPanels {};
    std::array<sfui::DragHandle*, kNumSrc> srcHandles {};
    std::array<std::unique_ptr<sfui::LockButton>, kNumLockSrc> srcLockButtons;     // LFO 1-3, envelope
    unsigned lastSyncMask = ~0u;
    bool lastLimiting = false;
    sfui::Panel* outPanel = nullptr;
    std::unique_ptr<sfui::ProfileButton> profileButton;

    // chain order / dragging a module box
    ShiftForgeProcessor::ChainOrder order {};
    unsigned lastOrderVersion = 0;
    int dragModule = -1, grabOffsetX = 0;
    juce::ComponentAnimator animator;
    juce::TooltipWindow tooltipWindow { this, 700 };
    juce::String lastPresetName;

    int dragSrc = -1;                                  // modulation source currently being dragged (or -1)
    bool bypassed = false;
    int lastDelayMode = -1;
    unsigned lastOnMask = 0;

    std::unique_ptr<sfui::ModView> lfo1View, lfo2View, lfo3View, envView;
    std::unique_ptr<sfui::CurveEditor> curveEditor;
    juce::TextButton shapesButton { "Shapes..." };

    juce::ComboBox presetBox, scaleBox;
    // undo / redo: a global mouse watcher notices when the user finished an action, then the timer records a checkpoint
    struct ActionWatcher : juce::MouseListener
    {
        std::function<void()> onAction;
        void mouseUp (const juce::MouseEvent&) override { if (onAction) onAction(); }
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override { if (onAction) onAction(); }
    } actionWatcher;
    int checkpointTicks = 0;
    void refreshUndoButtons();
    sfui::IconButton undoButton { "Undo", sfui::theme::icon::undo }, redoButton { "Redo", sfui::theme::icon::redo };

    juce::TextButton saveButton { "Save..." }, folderButton { "Folder" }, randomButton { "RANDOMISE" };
    sfui::LearnToggle shuffleToggle;
    juce::Label statusLabel;
    int statusTicks = 0;
    juce::Array<juce::File> userPresetFiles;
    juce::Label presetLabel { {}, "Preset" }, scaleLabel { {}, "Scale" };

    unsigned lastMapVersion = 0;
    int lastLearn = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};

class ShiftForgeEditor : public juce::AudioProcessorEditor
{
public:
    explicit ShiftForgeEditor (ShiftForgeProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    MainPanel& getPanel() { return panel; }

private:
    ShiftForgeProcessor& processor;
    MainPanel panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ShiftForgeEditor)
};

#pragma once
#include <JuceHeader.h>

class TrackPad : public juce::TextButton
{
public:
    TrackPad(int index, int colourIndex)
        : slotIndex(index), colourIndex(colourIndex)
    {
        setClickingTogglesState(false);
    }

    int slotIndex;
    int colourIndex;
    bool assigned = false;
    bool armed = false;
    juce::File file;
};

class FuturisticLookAndFeel : public juce::LookAndFeel_V4
{
public:
    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override
    {
        if (dynamic_cast<TrackPad*>(&button) != nullptr)
            return juce::Font("Consolas", (float) buttonHeight * 0.32f, juce::Font::bold);

        return LookAndFeel_V4::getTextButtonFont(button, buttonHeight);
    }

    juce::Font getLabelFont(juce::Label& label) override
    {
        return juce::Font("Consolas", label.getFont().getHeight(), juce::Font::bold);
    }
};

class MainComponent : public juce::Component,
                       public juce::FileBrowserListener,
                       private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    void selectionChanged() override {}
    void fileClicked(const juce::File&, const juce::MouseEvent&) override {}
    void fileDoubleClicked(const juce::File& file) override;
    void browserRootChanged(const juce::File&) override {}

private:
    void timerCallback() override;
    void assignFileToPad(TrackPad& pad, const juce::File& file);
    void playPad(TrackPad& pad);
    void rebuildPadLayout();
    void filterFiles(const juce::String& search);
    void setDensity(int newDensity);

    FuturisticLookAndFeel lookAndFeel;

    juce::AudioFormatManager formatManager;
    juce::AudioDeviceManager deviceManager;
    juce::AudioTransportSource transportSource;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioSourcePlayer audioSourcePlayer;

    juce::TextEditor searchBox;
    juce::TimeSliceThread fileScanThread { "fileScan" };
    std::unique_ptr<juce::DirectoryContentsList> directoryList;
    std::unique_ptr<juce::WildcardFileFilter> fileFilter;
    std::unique_ptr<juce::FileTreeComponent> fileTree;
    juce::File rootFolder;

    juce::Viewport padViewport;
    juce::Component padContainer;
    static constexpr int numPads = 6;
    juce::OwnedArray<TrackPad> pads;
    TrackPad* currentlyPlayingPad = nullptr;
    TrackPad* armedPad = nullptr;

    juce::Label selectedTrackLabel;
    juce::Slider volumeSlider;
    juce::Slider fadeInSlider;
    juce::Slider fadeOutSlider;
    juce::ToggleButton loopToggle { "Loop" };
    juce::TextButton stopButton { "Stop" };

    juce::TextButton compactBtn;
    juce::TextButton mediumBtn;
    juce::TextButton largeBtn;
    int density = 2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
#pragma once
#include <JuceHeader.h>

// Un "pad" dispara un archivo de audio precargado.
class TrackPad : public juce::TextButton
{
public:
    explicit TrackPad(const juce::File& audioFile)
        : juce::TextButton(audioFile.getFileNameWithoutExtension()),
          file(audioFile)
    {
        setClickingTogglesState(false);
    }

    juce::File file;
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

    // FileBrowserListener: doble click en un archivo lo agrega como pad
    void selectionChanged() override {}
    void fileClicked(const juce::File&, const juce::MouseEvent&) override {}
    void fileDoubleClicked(const juce::File& file) override;
    void browserRootChanged(const juce::File&) override {}

private:
    void timerCallback() override;
    void addPadForFile(const juce::File& file);
    void playFile(const juce::File& file, TrackPad* padPressed);
    void rebuildPadLayout();
    void filterFiles(const juce::String& search);

    // --- Audio ---
    juce::AudioFormatManager formatManager;
    juce::AudioDeviceManager deviceManager;
    juce::AudioTransportSource transportSource;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioSourcePlayer audioSourcePlayer;

    // --- Buscador de carpetas (sidebar) ---
    juce::TextEditor searchBox;
    juce::TimeSliceThread fileScanThread { "fileScan" };
    std::unique_ptr<juce::DirectoryContentsList> directoryList;
    std::unique_ptr<juce::FileTreeComponent> fileTree;
    juce::File rootFolder;

    // --- Grid de pads (tracks precargados) ---
    juce::Viewport padViewport;
    juce::Component padContainer;
    juce::OwnedArray<TrackPad> pads;
    TrackPad* currentlyPlayingPad = nullptr;

    // --- Panel de edicion minima ---
    juce::Label selectedTrackLabel;
    juce::Slider volumeSlider;
    juce::Slider fadeInSlider;
    juce::Slider fadeOutSlider;
    juce::ToggleButton loopToggle { "Loop" };
    juce::TextButton stopButton { "Detener" };

    // --- Selector de densidad de visualizacion ---
    juce::TextButton compactBtn  { "Compacta" };
    juce::TextButton mediumBtn   { "Media" };
    juce::TextButton largeBtn    { "Grande / en vivo" };
    enum class Density { compact, medium, large };
    Density density = Density::medium;
    void setDensity(Density d);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};

#include "MainComponent.h"

namespace Colours2
{
    const juce::Colour bg        { 0xff08080d };
    const juce::Colour panel     { 0xff101018 };
    const juce::Colour panel2    { 0xff15151f };
    const juce::Colour line      { 0xff2a2a38 };
    const juce::Colour text      { 0xfff2f2f5 };
    const juce::Colour textDim   { 0xff8b8b9c };
    const juce::Colour magenta   { 0xffff2fd6 };
    const juce::Colour cyan      { 0xff00f0ff };
    const juce::Colour lime      { 0xffc8ff00 };
    const juce::Colour orange    { 0xffff7a1a };
}

MainComponent::MainComponent()
{
    formatManager.registerBasicFormats();
    audioSourcePlayer.setSource(&transportSource);
    deviceManager.initialiseWithDefaultDevices(0, 2);
    deviceManager.addAudioCallback(&audioSourcePlayer);

    // Carpeta inicial de busqueda: Musica del usuario (cambiala si queres otra por defecto)
    rootFolder = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
    directoryList = std::make_unique<juce::DirectoryContentsList>(nullptr, fileScanThread);
    directoryList->setDirectory(rootFolder, true, true);
    fileScanThread.startThread();

    fileTree = std::make_unique<juce::FileTreeComponent>(*directoryList);
    fileTree->addListener(this);
    fileTree->setColour(juce::FileTreeComponent::backgroundColourId, Colours2::panel);
    addAndMakeVisible(*fileTree);

    searchBox.setTextToShowWhenEmpty("Buscar track o carpeta...", Colours2::textDim);
    searchBox.setColour(juce::TextEditor::backgroundColourId, Colours2::panel2);
    searchBox.setColour(juce::TextEditor::textColourId, Colours2::text);
    searchBox.setColour(juce::TextEditor::outlineColourId, Colours2::line);
    searchBox.onTextChange = [this] { filterFiles(searchBox.getText()); };
    addAndMakeVisible(searchBox);

    padViewport.setViewedComponent(&padContainer, false);
    padViewport.setScrollBarsShown(true, false);
    addAndMakeVisible(padViewport);

    // Panel de edicion
    selectedTrackLabel.setText("Sin track seleccionado", juce::dontSendNotification);
    selectedTrackLabel.setColour(juce::Label::textColourId, Colours2::cyan);
    selectedTrackLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    addAndMakeVisible(selectedTrackLabel);

    auto setupSlider = [this](juce::Slider& s, double minV, double maxV, double def)
    {
        s.setRange(minV, maxV);
        s.setValue(def);
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 18);
        s.setColour(juce::Slider::trackColourId, Colours2::magenta);
        s.setColour(juce::Slider::thumbColourId, Colours2::magenta);
        addAndMakeVisible(s);
    };
    setupSlider(volumeSlider, -24.0, 6.0, -3.0);
    setupSlider(fadeInSlider, 0.0, 5.0, 0.2);
    setupSlider(fadeOutSlider, 0.0, 5.0, 0.8);
    volumeSlider.onValueChange = [this]
    {
        transportSource.setGain(juce::Decibels::decibelsToGain((float) volumeSlider.getValue()));
    };

    loopToggle.setColour(juce::ToggleButton::textColourId, Colours2::textDim);
    loopToggle.setColour(juce::ToggleButton::tickColourId, Colours2::lime);
    addAndMakeVisible(loopToggle);

    stopButton.onClick = [this]
    {
        transportSource.stop();
        if (currentlyPlayingPad != nullptr)
        {
            currentlyPlayingPad->setColour(juce::TextButton::buttonColourId, Colours2::panel2);
            currentlyPlayingPad = nullptr;
        }
    };
    addAndMakeVisible(stopButton);

    // Selector de densidad
    for (auto* b : { &compactBtn, &mediumBtn, &largeBtn })
        addAndMakeVisible(*b);

    compactBtn.onClick = [this] { setDensity(Density::compact); };
    mediumBtn.onClick  = [this] { setDensity(Density::medium); };
    largeBtn.onClick   = [this] { setDensity(Density::large); };

    addAndMakeVisible(padContainer);

    setSize(1100, 700);
    startTimerHz(15);
}

MainComponent::~MainComponent()
{
    deviceManager.removeAudioCallback(&audioSourcePlayer);
    audioSourcePlayer.setSource(nullptr);
    fileScanThread.stopThread(2000);
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(Colours2::bg);

    // separadores
    g.setColour(Colours2::line);
    g.drawLine(0, 56, (float) getWidth(), 56, 1.0f);          // debajo del switcher
    g.drawLine(270, 56, 270, (float) getHeight(), 1.0f);       // sidebar
    g.drawLine((float) getWidth() - 260, 56, (float) getWidth() - 260, (float) getHeight(), 1.0f); // editor
}

void MainComponent::resized()
{
    auto area = getLocalBounds();

    // barra superior: selector de densidad
    auto top = area.removeFromTop(56).reduced(12, 10);
    compactBtn.setBounds(top.removeFromLeft(100));
    top.removeFromLeft(6);
    mediumBtn.setBounds(top.removeFromLeft(80));
    top.removeFromLeft(6);
    largeBtn.setBounds(top.removeFromLeft(140));

    // sidebar izquierdo
    auto sidebar = area.removeFromLeft(270).reduced(12);
    searchBox.setBounds(sidebar.removeFromTop(32));
    sidebar.removeFromTop(8);
    fileTree->setBounds(sidebar);

    // panel derecho: edicion
    auto editor = area.removeFromRight(260).reduced(14);
    selectedTrackLabel.setBounds(editor.removeFromTop(24));
    editor.removeFromTop(10);
    volumeSlider.setBounds(editor.removeFromTop(24));
    editor.removeFromTop(8);
    fadeInSlider.setBounds(editor.removeFromTop(24));
    editor.removeFromTop(8);
    fadeOutSlider.setBounds(editor.removeFromTop(24));
    editor.removeFromTop(10);
    loopToggle.setBounds(editor.removeFromTop(24));
    editor.removeFromTop(10);
    stopButton.setBounds(editor.removeFromTop(30));

    // centro: grid de pads
    padViewport.setBounds(area.reduced(12));
    rebuildPadLayout();
}

void MainComponent::setDensity(Density d)
{
    density = d;
    compactBtn.setToggleState(d == Density::compact, juce::dontSendNotification);
    mediumBtn.setToggleState(d == Density::medium, juce::dontSendNotification);
    largeBtn.setToggleState(d == Density::large, juce::dontSendNotification);
    rebuildPadLayout();
}

void MainComponent::fileDoubleClicked(const juce::File& file)
{
    if (file.hasFileExtension("wav;aif;aiff;mp3;flac;ogg"))
        addPadForFile(file);
}

void MainComponent::addPadForFile(const juce::File& file)
{
    for (auto* p : pads)
        if (p->file == file) return; // ya existe

    auto* pad = new TrackPad(file);
    pad->setColour(juce::TextButton::buttonColourId, Colours2::panel2);
    pad->setColour(juce::TextButton::textColourOnId, Colours2::text);
    pad->setColour(juce::TextButton::textColourOffId, Colours2::text);
    pad->onClick = [this, pad] { playFile(pad->file, pad); };
    pads.add(pad);
    padContainer.addAndMakeVisible(pad);
    rebuildPadLayout();
}

void MainComponent::rebuildPadLayout()
{
    int cols = density == Density::compact ? 6 : (density == Density::medium ? 4 : 3);
    int padH = density == Density::compact ? 70 : (density == Density::medium ? 110 : 170);
    int gap  = 12;

    int w = padViewport.getWidth() - padViewport.getScrollBarThickness() - gap;
    if (w <= 0) w = 600;
    int cellW = (w - gap * (cols - 1)) / juce::jmax(1, cols);

    int x = 0, y = 0, col = 0;
    for (auto* pad : pads)
    {
        pad->setBounds(x, y, cellW, padH);
        col++;
        if (col >= cols) { col = 0; x = 0; y += padH + gap; }
        else x += cellW + gap;
    }
    int rows = (pads.size() + cols - 1) / cols;
    padContainer.setSize(w, juce::jmax(padViewport.getHeight(), rows * (padH + gap)));
}

void MainComponent::filterFiles(const juce::String& search)
{
    directoryList->setDirectory(rootFolder, true, true);
    directoryList->setFilenameFilter(search.isEmpty()
        ? nullptr
        : std::make_unique<juce::WildcardFileFilter>("*" + search + "*", "*", "busqueda"));
}

void MainComponent::playFile(const juce::File& file, TrackPad* padPressed)
{
    auto* reader = formatManager.createReaderFor(file);
    if (reader == nullptr) return;

    auto newSource = std::make_unique<juce::AudioFormatReaderSource>(reader, true);
    transportSource.stop();
    transportSource.setSource(newSource.get(), 0, nullptr, reader->sampleRate);
    readerSource = std::move(newSource);
    transportSource.setLooping(loopToggle.getToggleState());
    transportSource.setPosition(0.0);
    transportSource.start();

    if (currentlyPlayingPad != nullptr)
        currentlyPlayingPad->setColour(juce::TextButton::buttonColourId, Colours2::panel2);

    padPressed->setColour(juce::TextButton::buttonColourId, Colours2::panel);
    currentlyPlayingPad = padPressed;
    selectedTrackLabel.setText(file.getFileNameWithoutExtension(), juce::dontSendNotification);
}

void MainComponent::timerCallback()
{
    // placeholder: aca a futuro se puede refrescar progreso de reproduccion,
    // indicador de "playing" con blink, etc.
}

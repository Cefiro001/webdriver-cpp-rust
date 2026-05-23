use rswebdriver::{Browser, By, WebDriver, WebDriverConfig};

fn main() -> Result<(), Box<dyn std::error::Error>> {
    let mut config = WebDriverConfig::default();
    config.browser.browser = Browser::Firefox;
    config.browser.headless = true;
    config.debug.enabled = true;
    config.debug.dump_http = true;

    let driver = WebDriver::new(config)?;
    driver.get("https://example.com/")?;

    println!("URL: {}", driver.current_url()?);
    println!("Title: {}", driver.title()?);

    let heading = driver.find_element(By::css_selector("h1"))?;
    println!("H1: {}", heading.text()?);

    driver.quit()?;
    Ok(())
}

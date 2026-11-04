import { useEffect, useMemo, useState } from 'react';

const API_BASE = (import.meta.env.VITE_API_BASE_URL || 'http://localhost:8080/api').replace(/\/$/, '');

const demoItems = [
  { id: 'demo-1', title: 'The Design of Everyday Things', category: 'Books', condition: 'Good', sharingType: 'free', pricePerDay: 0, ownerName: 'Ananya R.', college: 'Your campus', image: 'https://images.unsplash.com/photo-1544947950-fa07a98d237f?auto=format&fit=crop&w=900&q=85' },
  { id: 'demo-2', title: 'Canon film camera', category: 'Electronics', condition: 'Like new', sharingType: 'paid', pricePerDay: 40, ownerName: 'Rohan M.', college: 'Your campus', image: 'https://images.unsplash.com/photo-1516035069371-29a1b244cc32?auto=format&fit=crop&w=900&q=85' },
  { id: 'demo-3', title: 'Acoustic guitar', category: 'Sports & hobbies', condition: 'Good', sharingType: 'free', pricePerDay: 0, ownerName: 'Meera S.', college: 'Your campus', image: 'https://images.unsplash.com/photo-1510915361894-db8b60106cb1?auto=format&fit=crop&w=900&q=85' },
  { id: 'demo-4', title: 'Desk lamp', category: 'Home & living', condition: 'Like new', sharingType: 'giveaway', pricePerDay: 0, ownerName: 'Kabir P.', college: 'Your campus', image: 'https://images.unsplash.com/photo-1507473885765-e6ed057f782c?auto=format&fit=crop&w=900&q=85' },
];

const categories = [
  { name: 'Books', icon: '📚' },
  { name: 'Electronics', icon: '🎧' },
  { name: 'Home & living', icon: '🪴' },
  { name: 'Clothing', icon: '👕' },
  { name: 'Sports & hobbies', icon: '🏸' },
  { name: 'Other', icon: '✨' },
];

function ArrowIcon() {
  return <svg aria-hidden="true" viewBox="0 0 20 20" fill="none"><path d="M4 10h12m-5-5 5 5-5 5" stroke="currentColor" strokeWidth="1.7" strokeLinecap="round" strokeLinejoin="round" /></svg>;
}

function Header() {
  const [menuOpen, setMenuOpen] = useState(false);
  return <header className="site-header"><a className="brand" href="#home" aria-label="Borrow and Give home"><span className="brand-mark">b<span>+</span></span><span>borrow<span className="brand-amp">&amp;</span>give</span></a>
    <button className="menu-toggle" aria-label="Toggle navigation" aria-expanded={menuOpen} onClick={() => setMenuOpen(!menuOpen)}>{menuOpen ? '✕' : '☰'}</button>
    <nav className={menuOpen ? 'main-nav is-open' : 'main-nav'} aria-label="Main navigation" onClick={() => setMenuOpen(false)}><a href="#browse">Explore</a><a href="#how-it-works">How it works</a><a href="#community">Our community</a><a className="nav-cta" href="#browse">Find something <ArrowIcon /></a></nav>
  </header>;
}

function ItemCard({ item }) {
  const [saved, setSaved] = useState(false);
  const isPaid = item.sharingType === 'paid';
  const isGiveaway = item.sharingType === 'giveaway';
  const image = item.image || demoItems[0].image;
  return <article className="item-card">
    <div className="item-image-wrap"><img className="item-image" src={image} alt={item.title} loading="lazy" /><span className="item-badge">{isPaid ? `₹${item.pricePerDay || 0} / day` : isGiveaway ? 'Free to keep' : 'Free to borrow'}</span>
      <button className={saved ? 'save-button saved' : 'save-button'} aria-label={saved ? `Remove ${item.title} from saved items` : `Save ${item.title}`} aria-pressed={saved} onClick={() => setSaved(!saved)}>{saved ? '♥' : '♡'}</button></div>
    <div className="item-details"><div className="item-meta"><span>{item.category || 'Campus find'}</span><span className="meta-dot" />{item.condition || 'Good'}</div><h3>{item.title}</h3><div className="item-owner"><span className="avatar">{(item.ownerName || 'S').split(' ').map((part) => part[0]).join('').slice(0, 2)}</span><span>{item.ownerName || 'Student'} <small>· {item.college || 'Your campus'}</small></span><button aria-label={`View ${item.title}`} className="card-arrow"><ArrowIcon /></button></div></div>
  </article>;
}

function App() {
  const [items, setItems] = useState(demoItems);
  const [search, setSearch] = useState('');
  const [activeCategory, setActiveCategory] = useState('All items');
  const [apiStatus, setApiStatus] = useState('demo');

  useEffect(() => {
    let cancelled = false;
    fetch(`${API_BASE}/items`)
      .then((response) => { if (!response.ok) throw new Error('Could not load items'); return response.json(); })
      .then((data) => { if (!cancelled && Array.isArray(data) && data.length) { setItems(data); setApiStatus('live'); } })
      .catch(() => { if (!cancelled) setApiStatus('demo'); });
    return () => { cancelled = true; };
  }, []);

  const filteredItems = useMemo(() => items.filter((item) => {
    const matchesCategory = activeCategory === 'All items' || item.category?.toLowerCase() === activeCategory.toLowerCase();
    const phrase = search.trim().toLowerCase();
    const matchesSearch = !phrase || `${item.title} ${item.category} ${item.description || ''}`.toLowerCase().includes(phrase);
    return matchesCategory && matchesSearch;
  }).slice(0, 4), [items, activeCategory, search]);

  function searchSubmit(event) {
    event.preventDefault();
    document.querySelector('#featured')?.scrollIntoView({ behavior: 'smooth' });
  }

  return <>
    <Header />
    <main>
      <section className="hero" id="home"><div className="hero-inner"><div className="hero-copy"><span className="eyebrow"><span className="eyebrow-dot" /> GOOD THINGS, SHARED</span><h1>Campus life is better <em>when we share.</em></h1><p className="hero-description">Borrow what you need, pass on what you don't. Find your next useful thing from students right around you.</p>
        <form className="search-box" onSubmit={searchSubmit}><span className="search-icon" aria-hidden="true">⌕</span><label className="sr-only" htmlFor="item-search">Search for items</label><input id="item-search" value={search} onChange={(event) => setSearch(event.target.value)} placeholder="What are you looking for?" /><button type="submit">Find an item <ArrowIcon /></button></form>
        <div className="hero-note"><span className="avatar-stack"><i>A</i><i>R</i><i>M</i></span><span>Made for students, <strong>by students</strong></span></div>
      </div><div className="hero-art" aria-label="A student browsing useful things to borrow"><img src="https://images.unsplash.com/photo-1524995997946-a1c2e315a42f?auto=format&fit=crop&w=1100&q=90" alt="A cozy study space with books" /><div className="floating-note"><span className="note-icon">✳</span><span><strong>Good things go around.</strong><small>Pass it on when you're done.</small></span></div><div className="art-stamp">SHARE<br />A LITTLE<br />GOOD ✳</div></div></div><div className="hero-bottom"><span>YOUR CAMPUS, A LITTLE MORE CONNECTED</span><span>Borrow · Give · Repeat <b>↗</b></span></div></section>

      <section className="section categories-section" id="browse"><div className="section-heading"><div><span className="eyebrow">A PLACE FOR EVERYTHING</span><h2>What are you <em>in need of?</em></h2></div><a className="text-link" href="#featured">Browse all items <ArrowIcon /></a></div><div className="category-list"><button className={activeCategory === 'All items' ? 'category-pill active' : 'category-pill'} onClick={() => setActiveCategory('All items')}><span>✦</span>All items</button>{categories.map((category) => <button key={category.name} className={activeCategory === category.name ? 'category-pill active' : 'category-pill'} onClick={() => setActiveCategory(category.name)}><span>{category.icon}</span>{category.name}</button>)}</div></section>

      <section className="section featured-section" id="featured"><div className="section-heading"><div><span className="eyebrow">GOOD FINDS NEAR YOU</span><h2>Recently <em>shared</em></h2></div><span className="campus-label"><span /> STUDENT COMMUNITY</span></div>
        {apiStatus === 'demo' && <p className="demo-note">Preview items shown · Start the API to see your campus listings.</p>}
        <div className="item-grid">{filteredItems.length ? filteredItems.map((item) => <ItemCard key={item.id} item={item} />) : <div className="empty-state"><span>🌱</span><h3>No finds just yet</h3><p>Try another search or category. Something good will turn up.</p><button className="text-link" onClick={() => { setSearch(''); setActiveCategory('All items'); }}>Show all items <ArrowIcon /></button></div>}</div>
        <a className="all-items-link" href="#browse">Explore the community <ArrowIcon /></a>
      </section>

      <section className="how-section" id="how-it-works"><div className="how-intro"><span className="eyebrow">EASY AS ONE, TWO, THREE</span><h2>Share a little.<br /><em>Get a lot back.</em></h2><p>A more thoughtful way to find the things you need—and help someone else along the way.</p><a className="light-link" href="#browse">Find your first find <ArrowIcon /></a></div><div className="steps"><article className="step"><span className="step-number">01</span><span className="step-icon">⌕</span><h3>Find your thing</h3><p>Search your campus for something to borrow, rent, or make yours for good.</p></article><article className="step"><span className="step-number">02</span><span className="step-icon">↗</span><h3>Say hello</h3><p>Reach out to a fellow student and arrange a simple campus handoff.</p></article><article className="step"><span className="step-number">03</span><span className="step-icon">♡</span><h3>Pass it on</h3><p>When you're done, return it or share something of your own. Good goes around.</p></article></div></section>

      <section className="community-strip" id="community"><span className="community-flower">✳</span><p>Less buying new. <em>More looking out for each other.</em></p><span className="community-flower">✳</span></section>
    </main>
    <footer className="site-footer"><a className="brand footer-brand" href="#home"><span className="brand-mark">b<span>+</span></span><span>borrow<span className="brand-amp">&amp;</span>give</span></a><p>Share more. Spend less. Waste less.</p><nav aria-label="Footer navigation"><a href="#browse">Explore items</a><a href="#how-it-works">How it works</a><a href="mailto:hello@borrowandgive.example">Get in touch</a></nav><span className="copyright">MADE FOR CAMPUS LIFE · © 2026 BORROW &amp; GIVE</span></footer>
  </>;
}

export default App;
